// jgpt.cpp
//
// Single-file Qt5 GUI + LLaMA loader/evaluator amalgamation.
// NOTE: This file assumes you have ggml.h, utils.h and the rest of the LLaMA/ggml sources
// available and linked into your build. Replace tokenizer/detokenizer placeholders
// with your project's real implementations (gpt_tokenize / gpt_vocab detokenizer).
//
// Build with Qt5 (Widgets, Concurrent) and link your ggml/llama implementation.

#include <QtWidgets>
#include <QtConcurrent>

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>
#include <sstream>
#include <limits>
#include <algorithm> // Added for sampling
#include <numeric>   // Added for sampling

#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__))
#include <signal.h>
#include <unistd.h>
#elif defined (_WIN32)
#include <signal.h>
#endif

// -----------------------------
// Begin: original llama includes and code (trimmed/adapted)
// -----------------------------
#include "ggml.h"
#include "utils.h" // contains the real gpt_vocab definition and helpers

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"
#define ANSI_BOLD          "\x1b[1m"

static const int EOS_TOKEN_ID = 2;

// determine number of model parts based on the dimension
static const std::map<int, int> LLAMA_N_PARTS = {
    { 4096, 1 },
    { 5120, 2 },
    { 6656, 4 },
    { 8192, 8 },
    };

// default hparams (LLaMA 7B)
struct llama_hparams {
    int32_t n_vocab = 32000;
    int32_t n_ctx   = 512;   // this is provided as user input?
    int32_t n_embd  = 4096;
    int32_t n_mult  = 256;
    int32_t n_head  = 32;
    int32_t n_layer = 32;
    int32_t n_rot   = 64;
    int32_t f16     = 1;
};

struct llama_layer {
    // normalization
    struct ggml_tensor * attention_norm;

    // attention
    struct ggml_tensor * wq;
    struct ggml_tensor * wk;
    struct ggml_tensor * wv;
    struct ggml_tensor * wo;

    // normalization
    struct ggml_tensor * ffn_norm;

    // ff
    struct ggml_tensor * w1;
    struct ggml_tensor * w2;
    struct ggml_tensor * w3;
};

struct llama_model {
    llama_hparams hparams;

    struct ggml_tensor * tok_embeddings;

    struct ggml_tensor * norm;
    struct ggml_tensor * output;

    std::vector<llama_layer> layers;

    // key + value memory
    struct ggml_tensor * memory_k;
    struct ggml_tensor * memory_v;

    //
    struct ggml_context * ctx = nullptr;
    std::map<std::string, struct ggml_tensor *> tensors;
};

// load the model's weights from a file
bool llama_model_load(const std::string & fname, llama_model & model, gpt_vocab & vocab, int n_ctx, ggml_type memory_type = GGML_TYPE_F32) {
    fprintf(stderr, "%s: loading model from '%s' - please wait ...\n", __func__, fname.c_str());

    // FIX: Using pubsetbuf with a local vector is risky/ineffective. Rely on OS paging.
    auto fin = std::ifstream(fname, std::ios::binary);
    if (!fin) {
        fprintf(stderr, "%s: failed to open '%s'\n", __func__, fname.c_str());
        return false;
    }

    // verify magic
    {
        uint32_t magic;
        fin.read((char *) &magic, sizeof(magic));
        if (magic != 0x67676d6c) {
            fprintf(stderr, "%s: invalid model file '%s' (bad magic)\n", __func__, fname.c_str());
            return false;
        }
    }

    int n_ff = 0;
    int n_parts = 0;

    // load hparams
    {
        auto & hparams = model.hparams;

        fin.read((char *) &hparams.n_vocab, sizeof(hparams.n_vocab));
        //fin.read((char *) &hparams.n_ctx,   sizeof(hparams.n_ctx));
        fin.read((char *) &hparams.n_embd,  sizeof(hparams.n_embd));
        fin.read((char *) &hparams.n_mult,  sizeof(hparams.n_mult));
        fin.read((char *) &hparams.n_head,  sizeof(hparams.n_head));
        fin.read((char *) &hparams.n_layer, sizeof(hparams.n_layer));
        fin.read((char *) &hparams.n_rot,   sizeof(hparams.n_rot));
        fin.read((char *) &hparams.f16,     sizeof(hparams.f16));

        hparams.n_ctx = n_ctx;

        n_ff = ((2*(4*hparams.n_embd)/3 + hparams.n_mult - 1)/hparams.n_mult)*hparams.n_mult;
        n_parts = LLAMA_N_PARTS.at(hparams.n_embd);

        fprintf(stderr, "%s: n_vocab = %d\n", __func__, hparams.n_vocab);
        fprintf(stderr, "%s: n_ctx   = %d\n", __func__, hparams.n_ctx);
        fprintf(stderr, "%s: n_embd  = %d\n", __func__, hparams.n_embd);
        fprintf(stderr, "%s: n_mult  = %d\n", __func__, hparams.n_mult);
        fprintf(stderr, "%s: n_head  = %d\n", __func__, hparams.n_head);
        fprintf(stderr, "%s: n_layer = %d\n", __func__, hparams.n_layer);
        fprintf(stderr, "%s: n_rot   = %d\n", __func__, hparams.n_rot);
        fprintf(stderr, "%s: f16     = %d\n", __func__, hparams.f16);
        fprintf(stderr, "%s: n_ff    = %d\n", __func__, n_ff);
        fprintf(stderr, "%s: n_parts = %d\n", __func__, n_parts);
    }

    // load vocab
    {
        std::string word;
        for (int i = 0; i < model.hparams.n_vocab; i++) {
            uint32_t len;
            fin.read((char *) &len, sizeof(len));

            word.resize(len);
            fin.read((char *) word.data(), len);

            vocab.token_to_id[word] = i;
            vocab.id_to_token[i] = word;
        }
    }

    // for the big tensors, we have the option to store the data in 16-bit floats or quantized
    // in order to save memory and also to speed up the computation
    ggml_type wtype = GGML_TYPE_COUNT;
    switch (model.hparams.f16) {
    case 0: wtype = GGML_TYPE_F32;  break;
    case 1: wtype = GGML_TYPE_F16;  break;
    case 2: wtype = GGML_TYPE_Q4_0; break;
    case 3: wtype = GGML_TYPE_Q4_1; break;
    default:
    {
        fprintf(stderr, "%s: invalid model file '%s' (bad f16 value %d)\n",
                __func__, fname.c_str(), model.hparams.f16);
        return false;
    }
    }

    auto & ctx = model.ctx;

    size_t ctx_size = 0;

    {
        const auto & hparams = model.hparams;

        const int n_embd  = hparams.n_embd;
        const int n_layer = hparams.n_layer;
        const int n_ctx   = hparams.n_ctx;
        const int n_vocab = hparams.n_vocab;

        ctx_size += n_embd*n_vocab*ggml_type_sizef(wtype); // tok_embeddings

        ctx_size += n_embd*ggml_type_sizef(GGML_TYPE_F32); // norm

        ctx_size += n_embd*n_vocab*ggml_type_sizef(wtype); // output

        ctx_size += n_layer*(n_embd*ggml_type_sizef(GGML_TYPE_F32)); // attention_norm

        ctx_size += n_layer*(n_embd*n_embd*ggml_type_sizef(wtype)); // wq
        ctx_size += n_layer*(n_embd*n_embd*ggml_type_sizef(wtype)); // wk
        ctx_size += n_layer*(n_embd*n_embd*ggml_type_sizef(wtype)); // wv
        ctx_size += n_layer*(n_embd*n_embd*ggml_type_sizef(wtype)); // wo

        ctx_size += n_layer*(n_embd*ggml_type_sizef(GGML_TYPE_F32)); // ffn_norm

        ctx_size += n_layer*(n_ff*n_embd*ggml_type_sizef(wtype)); // w1
        ctx_size += n_layer*(n_ff*n_embd*ggml_type_sizef(wtype)); // w2
        ctx_size += n_layer*(n_ff*n_embd*ggml_type_sizef(wtype)); // w3

        ctx_size += n_ctx*n_layer*n_embd*ggml_type_sizef(memory_type); // memory_k
        ctx_size += n_ctx*n_layer*n_embd*ggml_type_sizef(memory_type); // memory_v

        ctx_size += (5 + 10*n_layer)*256; // object overhead

        fprintf(stderr, "%s: ggml ctx size = %6.2f MB\n", __func__, ctx_size/(1024.0*1024.0));
    }

    // create the ggml context
    {
        struct ggml_init_params params = {
            /*.mem_size   =*/ ctx_size,
            /*.mem_buffer =*/ NULL,
            /*.no_alloc   =*/
        };

        model.ctx = ggml_init(params);
        if (!model.ctx) {
            fprintf(stderr, "%s: ggml_init() failed\n", __func__);
            return false;
        }
    }

    // prepare memory for the weights
    {
        const auto & hparams = model.hparams;

        const int n_embd  = hparams.n_embd;
        const int n_layer = hparams.n_layer;
        const int n_vocab = hparams.n_vocab;

        model.layers.resize(n_layer);

        model.tok_embeddings = ggml_new_tensor_2d(ctx, wtype, n_embd, n_vocab);

        model.norm   = ggml_new_tensor_1d(ctx, GGML_TYPE_F32, n_embd);
        model.output = ggml_new_tensor_2d(ctx, wtype,         n_embd, n_vocab);

        // map by name
        model.tensors["tok_embeddings.weight"] = model.tok_embeddings;

        model.tensors["norm.weight"]   = model.norm;
        model.tensors["output.weight"] = model.output;

        for (int i = 0; i < n_layer; ++i) {
            auto & layer = model.layers[i];

            layer.attention_norm = ggml_new_tensor_1d(ctx, GGML_TYPE_F32, n_embd);

            layer.wq = ggml_new_tensor_2d(ctx, wtype, n_embd, n_embd);
            layer.wk = ggml_new_tensor_2d(ctx, wtype, n_embd, n_embd);
            layer.wv = ggml_new_tensor_2d(ctx, wtype, n_embd, n_embd);
            layer.wo = ggml_new_tensor_2d(ctx, wtype, n_embd, n_embd);

            layer.ffn_norm = ggml_new_tensor_1d(ctx, GGML_TYPE_F32, n_embd);

            layer.w1 = ggml_new_tensor_2d(ctx, wtype, n_embd,   n_ff);
            layer.w2 = ggml_new_tensor_2d(ctx, wtype,   n_ff, n_embd);
            layer.w3 = ggml_new_tensor_2d(ctx, wtype, n_embd,   n_ff);

            // map by name
            model.tensors["layers." + std::to_string(i) + ".attention_norm.weight"] = layer.attention_norm;

            model.tensors["layers." + std::to_string(i) + ".attention.wq.weight"] = layer.wq;
            model.tensors["layers." + std::to_string(i) + ".attention.wk.weight"] = layer.wk;
            model.tensors["layers." + std::to_string(i) + ".attention.wv.weight"] = layer.wv;
            model.tensors["layers." + std::to_string(i) + ".attention.wo.weight"] = layer.wo;

            model.tensors["layers." + std::to_string(i) + ".ffn_norm.weight"] = layer.ffn_norm;

            model.tensors["layers." + std::to_string(i) + ".feed_forward.w1.weight"] = layer.w1;
            model.tensors["layers." + std::to_string(i) + ".feed_forward.w2.weight"] = layer.w2;
            model.tensors["layers." + std::to_string(i) + ".feed_forward.w3.weight"] = layer.w3;
        }
    }

    // key + value memory
    {
        const auto & hparams = model.hparams;

        const int n_embd  = hparams.n_embd;
        const int n_layer = hparams.n_layer;
        const int n_ctx   = hparams.n_ctx;

        const int n_mem      = n_layer*n_ctx;
        const int n_elements = n_embd*n_mem;

        model.memory_k = ggml_new_tensor_1d(ctx, memory_type, n_elements);
        model.memory_v = ggml_new_tensor_1d(ctx, memory_type, n_elements);

        const size_t memory_size = ggml_nbytes(model.memory_k) + ggml_nbytes(model.memory_v);

        fprintf(stderr, "%s: memory_size = %8.2f MB, n_mem = %d\n", __func__, memory_size/1024.0/1024.0, n_mem);
    }

    const size_t file_offset = fin.tellg();

    fin.close();

    std::vector<uint8_t> tmp;

    for (int i = 0; i < n_parts; ++i) {
        const int part_id = i;
        //const int part_id = n_parts - i - 1;

        std::string fname_part = fname;
        if (i > 0) {
            fname_part += "." + std::to_string(i);
        }

        fprintf(stderr, "%s: loading model part %d/%d from '%s'\n", __func__, i+1, n_parts, fname_part.c_str());

        fin = std::ifstream(fname_part, std::ios::binary);
        // fin.rdbuf()->pubsetbuf(f_buf.data(), f_buf.size()); // Removed unsafe buffer
        fin.seekg(file_offset);

        // load weights
        {
            int n_tensors = 0;
            size_t total_size = 0;

            fprintf(stderr, "%s: ", __func__);

            while (true) {
                int32_t n_dims;
                int32_t length;
                int32_t ftype;

                fin.read(reinterpret_cast<char *>(&n_dims), sizeof(n_dims));
                fin.read(reinterpret_cast<char *>(&length), sizeof(length));
                fin.read(reinterpret_cast<char *>(&ftype),  sizeof(ftype));

                if (fin.eof()) {
                    break;
                }

                int32_t nelements = 1;
                int32_t ne[2] = { 1, 1 };
                for (int i = 0; i < n_dims; ++i) {
                    fin.read(reinterpret_cast<char *>(&ne[i]), sizeof(ne[i]));
                    nelements *= ne[i];
                }

                std::string name(length, 0);
                fin.read(&name[0], length);

                if (model.tensors.find(name.data()) == model.tensors.end()) {
                    fprintf(stderr, "%s: unknown tensor '%s' in model file\n", __func__, name.data());
                    return false;
                }

                int split_type = 0;

                if (name.find("tok_embeddings") != std::string::npos) {
                    split_type = 0;
                } else if (name.find("layers") != std::string::npos) {
                    if (name.find("attention.wo.weight") != std::string::npos) {
                        split_type = 0;
                    } else if (name.find("feed_forward.w2.weight") != std::string::npos) {
                        split_type = 0;
                    } else {
                        split_type = 1;
                    }
                } else if (name.find("output") != std::string::npos) {
                    split_type = 1;
                }

                auto tensor = model.tensors[name.data()];

                if (n_dims == 1) {
                    if (ggml_nelements(tensor) != nelements) {
                        fprintf(stderr, "%s: tensor '%s' has wrong size in model file\n", __func__, name.data());
                        return false;
                    }
                } else {
                    if (ggml_nelements(tensor)/n_parts != nelements) {
                        fprintf(stderr, "%s: tensor '%s' has wrong size in model file\n", __func__, name.data());
                        return false;
                    }
                }

                if (n_dims == 1) {
                    if (tensor->ne[0] != ne[0] || tensor->ne[1] != ne[1]) {
                        fprintf(stderr, "%s: tensor '%s' has wrong shape in model file: got [%d, %d], expected [%d, %d]\n",
                                __func__, name.data(), (int)tensor->ne[0], (int)tensor->ne[1], ne[0], ne[1]);
                        return false;
                    }
                } else {
                    if (split_type == 0) {
                        if (tensor->ne[0]/n_parts != ne[0] || tensor->ne[1] != ne[1]) {
                            fprintf(stderr, "%s: tensor '%s' has wrong shape in model file: got [%d, %d], expected [%d, %d]\n",
                                    __func__, name.data(), (int)tensor->ne[0]/n_parts, (int)tensor->ne[1], ne[0], ne[1]);
                            return false;
                        }
                    } else {
                        if (tensor->ne[0] != ne[0] || tensor->ne[1]/n_parts != ne[1]) {
                            fprintf(stderr, "%s: tensor '%s' has wrong shape in model file: got [%d, %d], expected [%d, %d]\n",
                                    __func__, name.data(), (int)tensor->ne[0], (int)tensor->ne[1]/n_parts, ne[0], ne[1]);
                            return false;
                        }
                    }
                }

                size_t bpe = 0;

                switch (ftype) {
                case 0: bpe = ggml_type_size(GGML_TYPE_F32);  break;
                case 1: bpe = ggml_type_size(GGML_TYPE_F16);  break;
                case 2: bpe = ggml_type_size(GGML_TYPE_Q4_0); assert(ne[0] % 64 == 0); break;
                case 3: bpe = ggml_type_size(GGML_TYPE_Q4_1); assert(ne[0] % 64 == 0); break;
                default:
                {
                    fprintf(stderr, "%s: unknown ftype %d in model file\n", __func__, ftype);
                    return false;
                }
                };

                if (n_dims == 1 || n_parts == 1) {
                    if ((nelements*bpe)/ggml_blck_size(tensor->type) != ggml_nbytes(tensor)) {
                        fprintf(stderr, "%s: tensor '%s' has wrong size in model file: got %zu, expected %zu\n",
                                __func__, name.data(), ggml_nbytes(tensor), nelements*bpe);
                        return false;
                    }

                    if (part_id == 0) {
                        fin.read(reinterpret_cast<char *>(tensor->data), ggml_nbytes(tensor));
                    } else {
                        fin.seekg(ggml_nbytes(tensor), std::ios::cur);
                    }

                    total_size += ggml_nbytes(tensor);
                } else {
                    if ((nelements*bpe)/ggml_blck_size(tensor->type) != ggml_nbytes(tensor)/n_parts) {
                        fprintf(stderr, "%s: tensor '%s' has wrong size in model file: got %zu, expected %zu\n",
                                __func__, name.data(), ggml_nbytes(tensor)/n_parts, nelements*bpe);
                        return false;
                    }

                    if (split_type == 0) {
                        const int np0 = ne[0];

                        const size_t row_size = (tensor->ne[0]/ggml_blck_size(tensor->type))*ggml_type_size(tensor->type);
                        assert(row_size == tensor->nb[1]);

                        for (int i1 = 0; i1 < ne[1]; ++i1) {
                            const size_t offset_row = i1*row_size;
                            const size_t offset = offset_row + ((part_id*np0)/ggml_blck_size(tensor->type))*ggml_type_size(tensor->type);
                            fin.read(reinterpret_cast<char *>(tensor->data) + offset, row_size/n_parts);
                        }
                    } else {
                        const int np1 = ne[1];

                        const size_t row_size = (tensor->ne[0]/ggml_blck_size(tensor->type))*ggml_type_size(tensor->type);

                        for (int i1 = 0; i1 < ne[1]; ++i1) {
                            const size_t offset_row = (i1 + part_id*np1)*row_size;
                            fin.read(reinterpret_cast<char *>(tensor->data) + offset_row, row_size);
                        }
                    }

                    total_size += ggml_nbytes(tensor)/n_parts;
                }

                if (++n_tensors % 8 == 0) {
                    fprintf(stderr, ".");
                    fflush(stderr);
                }
            }

            fprintf(stderr, " done\n");

            fprintf(stderr, "%s: model size = %8.2f MB / num tensors = %d\n", __func__, total_size/1024.0/1024.0, n_tensors);
        }

        fin.close();
    }

    return true;
}

// evaluate the transformer
bool llama_eval(
    const llama_model & model,
    const int n_threads,
    const int n_past,
    const std::vector<gpt_vocab::id> & embd_inp,
    std::vector<float>         & embd_w,
    size_t                     & mem_per_token) {
    const int N = embd_inp.size();

    const auto & hparams = model.hparams;

    const int n_embd  = hparams.n_embd;
    const int n_layer = hparams.n_layer;
    const int n_ctx   = hparams.n_ctx;
    const int n_head  = hparams.n_head;
    const int n_vocab = hparams.n_vocab;
    const int n_rot   = hparams.n_embd/hparams.n_head;

    // FIX: Replaced unsafe static pointer with vector for thread safety and auto-cleanup.
    // NOTE: This allocation happens every evaluation step. For higher performance,
    // consider making this a member of ModelWorker and resizing as needed.
    size_t required_size = 512u * 1024 * 1024; // start with 512MB
    if (mem_per_token > 0 && mem_per_token * N > required_size) {
        required_size = (size_t)(1.1 * (mem_per_token * N));
    }
    std::vector<uint8_t> work_buffer(required_size);

    struct ggml_init_params params = {
        /*.mem_size   =*/ work_buffer.size(),
        /*.mem_buffer =*/ work_buffer.data(),
        /*.no_alloc   =*/
    };

    struct ggml_context * ctx0 = ggml_init(params);
    ggml_cgraph gf = {};
    gf.n_threads = n_threads;

    struct ggml_tensor * embd = ggml_new_tensor_1d(ctx0, GGML_TYPE_I32, N);
    memcpy(embd->data, embd_inp.data(), N*ggml_element_size(embd));

    struct ggml_tensor * inpL = ggml_get_rows(ctx0, model.tok_embeddings, embd);

    for (int il = 0; il < n_layer; ++il) {
        struct ggml_tensor * inpSA = inpL;

        struct ggml_tensor * cur;

        // norm
        {
            cur = ggml_rms_norm(ctx0, inpL);

            // cur = attention_norm*cur
            cur = ggml_mul(ctx0,
                           ggml_repeat(ctx0, model.layers[il].attention_norm, cur),
                           cur);
        }

        // self-attention
        {
            struct ggml_tensor * Qcur = ggml_mul_mat(ctx0, model.layers[il].wq, cur);
            struct ggml_tensor * Kcur = ggml_mul_mat(ctx0, model.layers[il].wk, cur);
            struct ggml_tensor * Vcur = ggml_mul_mat(ctx0, model.layers[il].wv, cur);

            // store key and value to memory
            if (N >= 1) {
                struct ggml_tensor * k = ggml_view_1d(ctx0, model.memory_k, N*n_embd, (ggml_element_size(model.memory_k)*n_embd)*(il*n_ctx + n_past));
                struct ggml_tensor * v = ggml_view_1d(ctx0, model.memory_v, N*n_embd, (ggml_element_size(model.memory_v)*n_embd)*(il*n_ctx + n_past));

                ggml_build_forward_expand(&gf, ggml_cpy(ctx0, Kcur, k));
                ggml_build_forward_expand(&gf, ggml_cpy(ctx0, Vcur, v));
            }

            // Q = Qcur.contiguous().view(n_embd/n_head, n_head, N).permute(0, 2, 1, 3)
            struct ggml_tensor * Q =
                ggml_permute(ctx0,
                             ggml_rope(ctx0,
                                       ggml_cpy(ctx0,
                                                Qcur,
                                                ggml_new_tensor_3d(ctx0, GGML_TYPE_F32, n_embd/n_head, n_head, N)),
                                       n_past, n_rot, 0),
                             0, 2, 1, 3);

            // K = Kmem.view(n_embd/n_head, n_head, n_past + N).permute(0, 2, 1, 3)
            struct ggml_tensor * K =
                ggml_permute(ctx0,
                             ggml_rope(ctx0,
                                       ggml_reshape_3d(ctx0,
                                                       ggml_view_1d(ctx0, model.memory_k, (n_past + N)*n_embd, il*n_ctx*ggml_element_size(model.memory_k)*n_embd),
                                                       n_embd/n_head, n_head, n_past + N),
                                       n_past, n_rot, 1),
                             0, 2, 1, 3);

            // K * Q
            struct ggml_tensor * KQ = ggml_mul_mat(ctx0, K, Q);

            // KQ_scaled = KQ / sqrt(n_embd/n_head)
            struct ggml_tensor * KQ_scaled =
                ggml_scale(ctx0,
                           KQ,
                           ggml_new_f32(ctx0, 1.0f/sqrt(float(n_embd)/n_head))
                           );

            // KQ_masked = mask_past(KQ_scaled)
            struct ggml_tensor * KQ_masked = ggml_diag_mask_inf(ctx0, KQ_scaled, n_past);

            // KQ = soft_max(KQ_masked)
            struct ggml_tensor * KQ_soft_max = ggml_soft_max(ctx0, KQ_masked);

            // V_trans = Vmem.view(n_embd/n_head, n_head, n_past + N).permute(1, 2, 0, 3).contiguous()
            struct ggml_tensor * V_trans =
                ggml_permute(ctx0,
                             ggml_reshape_3d(ctx0,
                                             ggml_view_1d(ctx0, model.memory_v, (n_past + N)*n_embd, il*n_ctx*ggml_element_size(model.memory_v)*n_embd),
                                             n_embd/n_head, n_head, n_past + N),
                             1, 2, 0, 3);

            // KQV = transpose(V) * KQ_soft_max
            struct ggml_tensor * KQV = ggml_mul_mat(ctx0, V_trans, KQ_soft_max);

            // KQV_merged = KQV.permute(0, 2, 1, 3)
            struct ggml_tensor * KQV_merged = ggml_permute(ctx0, KQV, 0, 2, 1, 3);

            // cur = KQV_merged.contiguous().view(n_embd, N)
            cur = ggml_cpy(ctx0,
                           KQV_merged,
                           ggml_new_tensor_2d(ctx0, GGML_TYPE_F32, n_embd, N));

            // projection (no bias)
            cur = ggml_mul_mat(ctx0,
                               model.layers[il].wo,
                               cur);
        }

        struct ggml_tensor * inpFF = ggml_add(ctx0, cur, inpSA);

        // feed-forward network
        {
            // norm
            {
                cur = ggml_rms_norm(ctx0, inpFF);

                // cur = ffn_norm*cur
                cur = ggml_mul(ctx0,
                               ggml_repeat(ctx0, model.layers[il].ffn_norm, cur),
                               cur);
            }

            struct ggml_tensor * tmp = ggml_mul_mat(ctx0,
                                                   model.layers[il].w3,
                                                   cur);


            cur = ggml_mul_mat(ctx0,
                               model.layers[il].w1,
                               cur);

            // SILU activation
            cur = ggml_silu(ctx0, cur);

            cur = ggml_mul(ctx0, cur, tmp);

            cur = ggml_mul_mat(ctx0,
                               model.layers[il].w2,
                               cur);
        }

        cur  = ggml_add(ctx0, cur, inpFF);

        // input for next layer
        inpL = cur;
    }

    // norm
    {
        inpL = ggml_rms_norm(ctx0, inpL);

        // inpL = norm*inpL
        inpL = ggml_mul(ctx0,
                        ggml_repeat(ctx0, model.norm, inpL),
                        inpL);
    }

    // lm_head
    {
        inpL = ggml_mul_mat(ctx0, model.output, inpL);
    }

    // run the computation
    ggml_build_forward_expand(&gf, inpL);
    ggml_graph_compute       (ctx0, &gf);

    // return result for just the last token
    embd_w.resize(n_vocab);
    memcpy(embd_w.data(), (float *) ggml_get_data(inpL) + (n_vocab*(N-1)), sizeof(float)*n_vocab);

    if (mem_per_token == 0) {
        mem_per_token = ggml_used_mem(ctx0)/N;
    }

    ggml_free(ctx0);

    return true;
}

static bool is_interacting = false;

#if defined (__unix__) || (defined (__APPLE__) && defined (__MACH__)) || defined (_WIN32)
void sigint_handler(int signo) {
    printf(ANSI_COLOR_RESET);
    printf("\n"); // this also force flush stdout.
    if (signo == SIGINT) {
        if (!is_interacting) {
            is_interacting=true;
        } else {
            _exit(130);
        }
    }
}
#endif

const char * llama_print_system_info(void) {
    static std::string s;

    s  = "";
    s += "AVX = "       + std::to_string(ggml_cpu_has_avx())       + " | ";
    s += "AVX2 = "      + std::to_string(ggml_cpu_has_avx2())      + " | ";
    s += "AVX512 = "    + std::to_string(ggml_cpu_has_avx512())    + " | ";
    s += "FMA = "       + std::to_string(ggml_cpu_has_fma())       + " | ";
    s += "NEON = "      + std::to_string(ggml_cpu_has_neon())      + " | ";
    s += "ARM_FMA = "   + std::to_string(ggml_cpu_has_arm_fma())   + " | ";
    s += "F16C = "      + std::to_string(ggml_cpu_has_f16c())      + " | ";
    s += "FP16_VA = "   + std::to_string(ggml_cpu_has_fp16_va())   + " | ";
    s += "WASM_SIMD = " + std::to_string(ggml_cpu_has_wasm_simd()) + " | ";
    s += "BLAS = "      + std::to_string(ggml_cpu_has_blas())      + " | ";
    s += "SSE3 = "      + std::to_string(ggml_cpu_has_sse3())      + " | ";
    s += "VSX = "       + std::to_string(ggml_cpu_has_vsx())       + " | ";

    return s.c_str();
}

// -----------------------------
// Qt GUI + worker integration
// -----------------------------

class ModelWorker : public QObject {
    Q_OBJECT
public:
    explicit ModelWorker(QObject *parent = nullptr)
        : QObject(parent),
        model_is_loaded_(false),
        n_ctx_(512),
        memory_type_(GGML_TYPE_F32) {
    }

    ~ModelWorker() {
        // FIX: Free model context if it was loaded
        if (model_.ctx) {
            ggml_free(model_.ctx);
            model_.ctx = nullptr;
        }
    }

public slots:
    void loadModel(const QString &path, int n_ctx, bool memory_f16) {
        const std::string fname = path.toStdString();
        n_ctx_ = n_ctx;
        memory_type_ = memory_f16 ? GGML_TYPE_F16 : GGML_TYPE_F32;

        emit statusMessage(QStringLiteral("Loading model: %1").arg(path));

        // Cleanup previous model if exists
        if (model_.ctx) {
            ggml_free(model_.ctx);
            model_.ctx = nullptr;
            model_.tensors.clear();
            model_.layers.clear();
        }

        bool ok = llama_model_load(fname, model_, vocab_, n_ctx_, memory_type_);
        if (!ok) {
            model_is_loaded_ = false;
            emit modelLoaded(false, QString::fromUtf8("Failed to load model: %1").arg(path));
            return;
        }

        model_is_loaded_ = true;
        emit modelLoaded(true, QString::fromUtf8("Model loaded: %1").arg(path));
    }

    void ask(const QString &prompt, int max_tokens = 128, int n_threads = 8,
             float temperature = 0.8f, int top_k = 40, float top_p = 0.9f, float repeat_penalty = 1.1f) {

        if (!model_is_loaded_) {
            emit error("Model not loaded");
            return;
        }

        // Tokenize prompt into ids
        std::vector<int> embd_inp;
        {
            // WARNING: This tokenizer splits by space. LLaMA models use SentencePiece.
            // Without a proper tokenizer (gpt_tokenize), output may be nonsensical.
            std::istringstream iss(prompt.toStdString());
            std::string token;
            while (iss >> token) {
                auto it = vocab_.token_to_id.find(token);
                if (it != vocab_.token_to_id.end()) embd_inp.push_back(it->second);
                else embd_inp.push_back(0); // fallback to unknown token id
            }
            if (embd_inp.empty()) {
                embd_inp.push_back(0);
            }
        }

        int n_past = 0;
        std::vector<int> generated_ids;

        // initial context is the prompt tokens
        std::vector<gpt_vocab::id> cur_input;
        cur_input.reserve(1 + embd_inp.size());
        for (int id : embd_inp) cur_input.push_back((gpt_vocab::id)id);

        size_t mem_per_token = 0;
        std::mt19937 rng(std::random_device{}());

        // Run decode loop
        for (int step = 0; step < max_tokens; ++step) {
            std::vector<float> logits;
            bool ok = llama_eval(model_, n_threads, n_past, cur_input, logits, mem_per_token);
            if (!ok) {
                emit error("llama_eval failed");
                return;
            }

            int best_id = 0;

            // FIX: Implemented sampling logic (Temperature, Top-K, Top-P)
            // Previously this section was purely greedy (argmax), ignoring user inputs.
            int n_vocab = model_.hparams.n_vocab;

            if (temperature <= 0.0f) {
                // Greedy sampling
                float max_val = -std::numeric_limits<float>::infinity();
                for (int i = 0; i < n_vocab; ++i) {
                    if (logits[i] > max_val) {
                        max_val = logits[i];
                        best_id = i;
                    }
                }
            } else {
                // Apply temperature
                for (int i = 0; i < n_vocab; ++i) {
                    logits[i] /= temperature;
                }

                // Apply softmax to get probabilities
                std::vector<float> probs(n_vocab);
                float max_logit = *std::max_element(logits.begin(), logits.end());
                float sum_exp = 0.0f;
                for (int i = 0; i < n_vocab; ++i) {
                    probs[i] = exp(logits[i] - max_logit);
                    sum_exp += probs[i];
                }
                for (int i = 0; i < n_vocab; ++i) {
                    probs[i] /= sum_exp;
                }

                // Top-K filtering
                std::vector<std::pair<float, int>> probs_idx;
                probs_idx.reserve(n_vocab);
                for (int i = 0; i < n_vocab; ++i) {
                    probs_idx.push_back({probs[i], i});
                }

                // Sort descending
                std::sort(probs_idx.begin(), probs_idx.end(), [](const std::pair<float, int> &a, const std::pair<float, int> &b) {
                    return a.first > b.first;
                });

                int k = std::min(top_k, n_vocab);
                while (k < n_vocab && probs_idx[k].first == probs_idx[k-1].first) k++; // keep ties

                // Top-P (Nucleus) filtering
                float cum_sum = 0.0f;
                int cutoff_idx = 0;
                for (int i = 0; i < k; ++i) {
                    cum_sum += probs_idx[i].first;
                    cutoff_idx = i;
                    if (cum_sum >= top_p) break;
                }

                // Sample from the top cutoff_idx + 1 candidates
                float r = std::uniform_real_distribution<float>(0.0f, cum_sum)(rng);
                float acc = 0.0f;
                best_id = probs_idx[cutoff_idx].second; // default to last in case of rounding errors
                for (int i = 0; i <= cutoff_idx; ++i) {
                    acc += probs_idx[i].first;
                    if (r <= acc) {
                        best_id = probs_idx[i].second;
                        break;
                    }
                }
            }

            // append token
            generated_ids.push_back(best_id);

            // stream partial token text
            QString token_text;
            auto it = vocab_.id_to_token.find(best_id);
            if (it != vocab_.id_to_token.end()) {
                token_text = QString::fromStdString(it->second);
            } else {
                // If it's a specific unknown token or EOS
                if (best_id == EOS_TOKEN_ID) {
                    // Do nothing for EOS visual
                } else {
                    token_text = QStringLiteral("");
                }
            }

            if (!token_text.isEmpty()) {
                emit partialResponse(token_text);
            }

            // stop on EOS token id
            if (best_id == EOS_TOKEN_ID) break;

            // prepare next input: single token
            cur_input.clear();
            cur_input.push_back((gpt_vocab::id)best_id);
            n_past += 1;
        }

        QString final_text;
        for (int id : generated_ids) {
            auto it = vocab_.id_to_token.find(id);
            if (it != vocab_.id_to_token.end()) final_text += QString::fromStdString(it->second);
        }

        emit finalResponse(final_text);
    }

signals:
    void modelLoaded(bool ok, const QString &message);
    void partialResponse(const QString &text); // streaming tokens
    void finalResponse(const QString &text);
    void error(const QString &message);
    void statusMessage(const QString &message);

private:
    // Not thread-safe across calls; only used from worker thread
    llama_model model_;
    gpt_vocab vocab_;
    bool model_is_loaded_;
    int n_ctx_;
    ggml_type memory_type_;
};

// -----------------------------
// MainWindow UI
// -----------------------------

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLoadModelClicked();
    void onSendClicked();
    void onModelLoaded(bool ok, const QString &message);
    void onPartialResponse(const QString &text);
    void onFinalResponse(const QString &text);
    void onError(const QString &message);
    void onStatusMessage(const QString &message);

private:
    void setupUi();
    void appendSystem(const QString &text);
    void appendUser(const QString &text);
    void appendModel(const QString &text);

    QWidget *uiWidget = nullptr;
    QPlainTextEdit *txtChat = nullptr;
    QTextEdit *editInput = nullptr;
    QPushButton *btnSend = nullptr;
    QPushButton *btnLoadModel = nullptr;
    QPushButton *btnStop = nullptr;
    QSpinBox *spinCtx = nullptr;
    QSpinBox *spinMaxTokens = nullptr;
    QSpinBox *spinThreads = nullptr;
    QDoubleSpinBox *spinTemperature = nullptr;
    QSpinBox *spinTopK = nullptr;
    QDoubleSpinBox *spinTopP = nullptr;
    QDoubleSpinBox *spinRepeatPenalty = nullptr;
    QCheckBox *chkMemoryF16 = nullptr;
    QLabel *lblModelPath = nullptr;
    QProgressBar *progressLoad = nullptr;

    ModelWorker *worker_;
    QThread workerThread_;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    worker_(new ModelWorker) {
    setupUi();

    // move worker to thread
    worker_->moveToThread(&workerThread_);

    // FIX: Proper thread cleanup. Worker is deleted by the signal.
    connect(&workerThread_, &QThread::finished, worker_, &QObject::deleteLater);

    workerThread_.start();
    workerThread_.load


    // connect UI signals
    connect(btnLoadModel, &QPushButton::clicked, this, &MainWindow::onLoadModelClicked);
    connect(btnSend, &QPushButton::clicked, this, &MainWindow::onSendClicked);

    // connect worker signals
    connect(worker_, &ModelWorker::modelLoaded, this, &MainWindow::onModelLoaded);
    connect(worker_, &ModelWorker::partialResponse, this, &MainWindow::onPartialResponse);
    connect(worker_, &ModelWorker::finalResponse, this, &MainWindow::onFinalResponse);
    connect(worker_, &ModelWorker::error, this, &MainWindow::onError);
    connect(worker_, &ModelWorker::statusMessage, this, &MainWindow::onStatusMessage);


}

MainWindow::~MainWindow() {
    // FIX: Gracefully stop thread.
    // Do NOT manually delete worker_; let deleteLater handle it to avoid double-free/race.
    workerThread_.quit();
    workerThread_.wait();
    delete uiWidget;
}

void MainWindow::setupUi() {
    uiWidget = new QWidget(this);
    setCentralWidget(uiWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(uiWidget);

    txtChat = new QPlainTextEdit(this);
    txtChat->setReadOnly(true);
    txtChat->setMinimumHeight(400);

    editInput = new QTextEdit(this);
    editInput->setFixedHeight(80);

    btnSend = new QPushButton("Send", this);
    btnLoadModel = new QPushButton("Load Model", this);
    btnStop = new QPushButton("Stop", this);

    spinCtx = new QSpinBox(this);
    spinCtx->setRange(1, 8192);
    spinCtx->setValue(512);
    QLabel *lblCtx = new QLabel("Context", this);

    spinMaxTokens = new QSpinBox(this);
    spinMaxTokens->setRange(1, 2048);
    spinMaxTokens->setValue(128);
    QLabel *lblMax = new QLabel("Max tokens", this);

    spinThreads = new QSpinBox(this);
    spinThreads->setRange(1, 64);
    spinThreads->setValue(4);
    QLabel *lblThreads = new QLabel("Threads", this);

    spinTemperature = new QDoubleSpinBox(this);
    spinTemperature->setRange(0.0, 5.0);
    spinTemperature->setSingleStep(0.1);
    spinTemperature->setValue(0.8); // Default temp

    spinTopK = new QSpinBox(this);
    spinTopK->setRange(1, 1000);
    spinTopK->setValue(40);

    spinTopP = new QDoubleSpinBox(this);
    spinTopP->setRange(0.0, 1.0);
    spinTopP->setSingleStep(0.01);
    spinTopP->setValue(0.95);

    spinRepeatPenalty = new QDoubleSpinBox(this);
    spinRepeatPenalty->setRange(0.1, 2.0);
    spinRepeatPenalty->setSingleStep(0.1);
    spinRepeatPenalty->setValue(1.1);

    chkMemoryF16 = new QCheckBox("Memory F16", this);
    chkMemoryF16->setChecked(true);

    lblModelPath = new QLabel("No model loaded", this);
    progressLoad = new QProgressBar(this);
    progressLoad->setRange(0, 100);
    progressLoad->setValue(0);

    QHBoxLayout *controls = new QHBoxLayout();
    controls->addWidget(btnLoadModel);
    controls->addStretch();
    controls->addWidget(lblCtx);
    controls->addWidget(spinCtx);
    controls->addWidget(lblMax);
    controls->addWidget(spinMaxTokens);
    controls->addWidget(lblThreads);
    controls->addWidget(spinThreads);
    controls->addWidget(chkMemoryF16);

    QHBoxLayout *inputRow = new QHBoxLayout();
    inputRow->addWidget(editInput);
    inputRow->addWidget(btnSend);

    mainLayout->addWidget(txtChat);
    mainLayout->addLayout(controls);
    mainLayout->addLayout(inputRow);

    setWindowTitle("jGPT - Qt LLaMA Chat");
    resize(900, 700);
}

void MainWindow::onLoadModelClicked() {
    QString fname = QFileDialog::getOpenFileName(this, "Open model file", QString(), "Model files (*.bin *.bin.*)");
    if (fname.isEmpty()) return;

    appendSystem(QStringLiteral("[system] Loading model: %1").arg(fname));
    // call worker->loadModel on worker thread
    QMetaObject::invokeMethod(worker_, "loadModel", Qt::QueuedConnection,
                              Q_ARG(QString, fname),
                              Q_ARG(int, spinCtx->value()),
                              Q_ARG(bool, chkMemoryF16->isChecked()));
}

void MainWindow::onSendClicked() {
    QString prompt = editInput->toPlainText().trimmed();
    if (prompt.isEmpty()) return;

    appendUser(prompt);
    editInput->clear();

    // clear any previous partials
    appendModel(QStringLiteral("Model: "));

    QMetaObject::invokeMethod(worker_, "ask", Qt::QueuedConnection,
                              Q_ARG(QString, prompt),
                              Q_ARG(int, spinMaxTokens->value()),
                              Q_ARG(int, spinThreads->value()),
                              Q_ARG(float, (float)spinTemperature->value()),
                              Q_ARG(int, spinTopK->value()),
                              Q_ARG(float, (float)spinTopP->value()),
                              Q_ARG(float, (float)spinRepeatPenalty->value()));
}

void MainWindow::onModelLoaded(bool ok, const QString &message) {
    if (ok) {
        appendSystem(message);
    } else {
        QMessageBox::critical(this, "Model load failed", message);
    }
}

void MainWindow::onPartialResponse(const QString &text) {
    // append without newline to simulate streaming
    QTextCursor c = txtChat->textCursor();
    c.movePosition(QTextCursor::End);
    c.insertText(text);
    txtChat->setTextCursor(c);
}

void MainWindow::onFinalResponse(const QString &text) {
    appendSystem(QStringLiteral("\n[done]"));
}

void MainWindow::onError(const QString &message) {
    QMessageBox::warning(this, "Error", message);
}

void MainWindow::onStatusMessage(const QString &message) {
    statusBar()->showMessage(message, 5000);
}

void MainWindow::appendSystem(const QString &text) {
    txtChat->appendPlainText(text);
}

void MainWindow::appendUser(const QString &text) {
    txtChat->appendPlainText(QStringLiteral("You: %1").arg(text));
}

void MainWindow::appendModel(const QString &text) {
    txtChat->appendPlainText(text);
}

// -----------------------------
// main
// -----------------------------
int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Optional: initialize ggml timing or other utilities if needed
    // ggml_time_init();

    MainWindow w;
    w.show();

    return a.exec();
}

#include "main.moc"
