// mini_stt.c
// Minimaler experimenteller Mini-STT: Kalibrierung (AEIOU) und Live-Erkennung
// Benötigt ALSA: -lasound
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <alsa/asoundlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

#define SR 16000
#define FRAME_SIZE 400      // 25 ms
#define HOP_SIZE   160      // 10 ms
#define BUFFER_FRAMES 1024

#define NUM_BANDS 6
#define VOW_COUNT 5
const char VOWELS[VOW_COUNT] = {'A','E','I','O','U'};

volatile sig_atomic_t stop_flag = 0;
void sigint_handler(int s){ stop_flag = 1; }

typedef struct {
    double s1, s2;
    double a0, a1, a2, b1, b2;
} Biquad;

void biquad_init_bandpass(Biquad *bq, double fs, double f0, double q){
    double w0 = 2.0 * M_PI * f0 / fs;
    double alpha = sin(w0)/(2.0*q);
    double b0 = alpha;
    double b1 = 0.0;
    double b2 = -alpha;
    double a0 = 1.0 + alpha;
    double a1 = -2.0 * cos(w0);
    double a2 = 1.0 - alpha;
    bq->a0 = b0/a0;
    bq->a1 = b1/a0;
    bq->a2 = b2/a0;
    bq->b1 = a1/a0;
    bq->b2 = a2/a0;
    bq->s1 = bq->s2 = 0.0;
}

double biquad_process_sample(Biquad *bq, double x){
    double y = bq->a0 * x + bq->a1 * bq->s1 + bq->a2 * bq->s2
               - bq->b1 * bq->s1 - bq->b2 * bq->s2;
    bq->s2 = bq->s1;
    bq->s1 = y;
    return y;
}

int setup_alsa_capture(snd_pcm_t **handle){
    int err;
    snd_pcm_t *pcm;
    if((err = snd_pcm_open(&pcm, "default", SND_PCM_STREAM_CAPTURE, 0)) < 0){
        fprintf(stderr, "ALSA open error (capture): %s\n", snd_strerror(err));
        return err;
    }
    snd_pcm_hw_params_t *params;
    snd_pcm_hw_params_alloca(&params);
    snd_pcm_hw_params_any(pcm, params);
    snd_pcm_hw_params_set_access(pcm, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(pcm, params, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_channels(pcm, params, 1);
    unsigned int rate = SR;
    snd_pcm_hw_params_set_rate_near(pcm, params, &rate, 0);
    snd_pcm_uframes_t frames = BUFFER_FRAMES;
    snd_pcm_hw_params_set_period_size_near(pcm, params, &frames, 0);
    if((err = snd_pcm_hw_params(pcm, params)) < 0){
        fprintf(stderr, "ALSA hw params error: %s\n", snd_strerror(err));
        snd_pcm_close(pcm);
        return err;
    }
    *handle = pcm;
    return 0;
}

// Struktur für gespeicherte Trainingsdaten: pro Vokal Anzahl Frames und alle Feature-Vektoren
typedef struct {
    char label;      // 'A','E','I','O','U'
    int32_t n_frames;
    // danach folgen n_frames * NUM_BANDS doubles
} TrainHeader;

int file_exists(const char *fn){
    FILE *f = fopen(fn,"rb");
    if(!f) return 0;
    fclose(f);
    return 1;
}

// Feature-Berechnung pro Frame: 6 Band-Energien
void compute_frame_features(double *frame, Biquad bps[NUM_BANDS], double out[NUM_BANDS]){
    // Hann window + filter energies
    double e_total = 0.0;
    for(int i=0;i<NUM_BANDS;i++) out[i]=0.0;
    for(int n=0;n<FRAME_SIZE;n++){
        double w = 0.5 * (1.0 - cos(2.0 * M_PI * n / (FRAME_SIZE-1)));
        double xn = frame[n] * w;
        e_total += xn*xn;
        for(int b=0;b<NUM_BANDS;b++){
            double y = biquad_process_sample(&bps[b], xn);
            out[b] += y*y;
        }
    }
    for(int b=0;b<NUM_BANDS;b++) out[b] /= FRAME_SIZE;
}

// Kalibrierung: nimmt für einen Vokal auf und gibt alle Frame-Features zurück (dynamisch)
double *record_and_extract(snd_pcm_t *pcm, Biquad bps[NUM_BANDS], int *out_frames, int record_seconds){
    int16_t inbuf[BUFFER_FRAMES];
    double frame[FRAME_SIZE];
    int frame_fill = 0;
    long total_samples_target = (long)record_seconds * SR;
    long total_samples = 0;
    int capacity_frames = 1024;
    double *features = malloc(sizeof(double) * NUM_BANDS * capacity_frames);
    if(!features) return NULL;
    *out_frames = 0;

    // Pre-fill frame buffer with zeros to avoid garbage
    memset(frame,0,sizeof(frame));
    frame_fill = 0;

    while(total_samples < total_samples_target){
        int frames = snd_pcm_readi(pcm, inbuf, BUFFER_FRAMES);
        if(frames == -EPIPE){
            snd_pcm_prepare(pcm);
            continue;
        } else if(frames < 0){
            frames = snd_pcm_recover(pcm, frames, 0);
            if(frames < 0) break;
            continue;
        }
        for(int i=0;i<frames;i++){
            double x = inbuf[i] / 32768.0;
            frame[frame_fill++] = x;
            total_samples++;
            if(frame_fill >= FRAME_SIZE){
                double feat[NUM_BANDS];
                compute_frame_features(frame, bps, feat);
                if(*out_frames >= capacity_frames){
                    capacity_frames *= 2;
                    double *tmp = realloc(features, sizeof(double)*NUM_BANDS*capacity_frames);
                    if(!tmp){ free(features); return NULL; }
                    features = tmp;
                }
                for(int b=0;b<NUM_BANDS;b++) features[(*out_frames)*NUM_BANDS + b] = feat[b];
                (*out_frames)++;
                // hop
                memmove(frame, frame + HOP_SIZE, (FRAME_SIZE - HOP_SIZE)*sizeof(double));
                frame_fill = FRAME_SIZE - HOP_SIZE;
            }
            if(total_samples >= total_samples_target) break;
        }
    }
    return features;
}

int save_training(const char *fn, double *all_feats[VOW_COUNT], int frames_per_vow[VOW_COUNT]){
    FILE *f = fopen(fn,"wb");
    if(!f) return -1;
    // simple header: magic + VOW_COUNT
    fwrite("MSTT",1,4,f);
    int32_t vc = VOW_COUNT;
    fwrite(&vc, sizeof(int32_t), 1, f);
    for(int v=0; v<VOW_COUNT; v++){
        TrainHeader th;
        th.label = VOWELS[v];
        th.n_frames = frames_per_vow[v];
        fwrite(&th, sizeof(TrainHeader), 1, f);
        // write all frames: each frame NUM_BANDS doubles
        if(th.n_frames > 0){
            fwrite(all_feats[v], sizeof(double), (size_t)th.n_frames * NUM_BANDS, f);
        }
    }
    fclose(f);
    return 0;
}

int load_training(const char *fn, double **centroids_out){
    FILE *f = fopen(fn,"rb");
    if(!f) return -1;
    char magic[5]={0};
    fread(magic,1,4,f);
    if(strcmp(magic,"MSTT")!=0){ fclose(f); return -2; }
    int32_t vc=0;
    fread(&vc,sizeof(int32_t),1,f);
    if(vc != VOW_COUNT){ fclose(f); return -3; }
    // compute centroids
    for(int v=0; v<VOW_COUNT; v++){
        TrainHeader th;
        if(fread(&th, sizeof(TrainHeader), 1, f) != 1){ fclose(f); return -4; }
        int n = th.n_frames;
        double *acc = calloc(NUM_BANDS, sizeof(double));
        if(n>0){
            double *buf = malloc(sizeof(double) * n * NUM_BANDS);
            if(!buf){ free(acc); fclose(f); return -5; }
            fread(buf, sizeof(double), n * NUM_BANDS, f);
            for(int i=0;i<n;i++){
                for(int b=0;b<NUM_BANDS;b++) acc[b] += buf[i*NUM_BANDS + b];
            }
            for(int b=0;b<NUM_BANDS;b++) acc[b] /= (double)n;
            free(buf);
        }
        centroids_out[v] = acc; // caller will free
    }
    fclose(f);
    return 0;
}

double euclid_dist(const double *a, const double *b){
    double s=0.0;
    for(int i=0;i<NUM_BANDS;i++){
        double d = a[i]-b[i];
        s += d*d;
    }
    return sqrt(s);
}

char classify_by_centroids(const double *feat, double **centroids){
    double best = 1e308;
    int bi = -1;
    for(int v=0; v<VOW_COUNT; v++){
        if(!centroids[v]) continue;
        double d = euclid_dist(feat, centroids[v]);
        if(d < best){ best = d; bi = v; }
    }
    if(bi<0) return '?';
    return VOWELS[bi];
}

int main(int argc, char **argv){
    signal(SIGINT, sigint_handler);

    // Bandpass center freqs derived from your formant table
    double f_centers[NUM_BANDS] = {300.0, 450.0, 750.0, 800.0, 1300.0, 2000.0};
    Biquad bps[NUM_BANDS];
    for(int i=0;i<NUM_BANDS;i++) biquad_init_bandpass(&bps[i], SR, f_centers[i], 3.0);

    const char *trainfile = "training.dat";
    if(!file_exists(trainfile)){
        // Calibration sequence
        printf("training.dat nicht gefunden. Starte Kalibrierung.\n");
        snd_pcm_t *pcm = NULL;
        if(setup_alsa_capture(&pcm) != 0){
            fprintf(stderr, "ALSA capture setup failed\n");
            return 1;
        }

        double *all_feats[VOW_COUNT];
        int frames_per_vow[VOW_COUNT];
        memset(all_feats,0,sizeof(all_feats));
        memset(frames_per_vow,0,sizeof(frames_per_vow));

        for(int v=0; v<VOW_COUNT; v++){
            char lab = VOWELS[v];
            printf("Jetzt \"%c\" einsprechen\n", lab);
            fflush(stdout);
            sleep(1);
            printf("NIMMT AUF!\n");
            fflush(stdout);
            // record ~2s
            int nframes = 0;
            double *feats = record_and_extract(pcm, bps, &nframes, 2);
            printf("STOPP\n");
            fflush(stdout);
            sleep(2);
            if(!feats){
                fprintf(stderr, "Aufnahme fehlgeschlagen für %c\n", lab);
                // free previous
                for(int j=0;j<v;j++) free(all_feats[j]);
                snd_pcm_close(pcm);
                return 1;
            }
            all_feats[v] = feats;
            frames_per_vow[v] = nframes;
            printf("Aufgenommen: %d Frames für %c\n", nframes, lab);
            fflush(stdout);
        }

        // save binary training.dat with all frames
        if(save_training(trainfile, all_feats, frames_per_vow) != 0){
            fprintf(stderr, "Fehler beim Speichern von %s\n", trainfile);
            for(int v=0; v<VOW_COUNT; v++) free(all_feats[v]);
            snd_pcm_close(pcm);
            return 1;
        }
        printf("Kalibrierung abgeschlossen. training.dat geschrieben. Programm beendet.\n");
        for(int v=0; v<VOW_COUNT; v++) free(all_feats[v]);
        snd_pcm_close(pcm);
        return 0;
    }

    // training.dat vorhanden -> Live-Modus
    printf("training.dat gefunden.\n");
    printf("Sprechen Sie wann sie wollen! Mit Strg+C abbrechen\n");

    // load centroids
    double *centroids[VOW_COUNT];
    for(int v=0; v<VOW_COUNT; v++) centroids[v]=NULL;
    if(load_training(trainfile, centroids) != 0){
        fprintf(stderr, "Fehler beim Laden von %s\n", trainfile);
        for(int v=0; v<VOW_COUNT; v++) if(centroids[v]) free(centroids[v]);
        return 1;
    }

    snd_pcm_t *pcm = NULL;
    if(setup_alsa_capture(&pcm) != 0){
        fprintf(stderr, "ALSA capture setup failed\n");
        for(int v=0; v<VOW_COUNT; v++) if(centroids[v]) free(centroids[v]);
        return 1;
    }

    int16_t inbuf[BUFFER_FRAMES];
    double frame[FRAME_SIZE];
    int frame_fill = 0;
    memset(frame,0,sizeof(frame));
    frame_fill = 0;

    // simple smoothing / segmentation
    const int STABLE_FRAMES = 5;
    char recent[STABLE_FRAMES];
    int recent_idx = 0;
    for(int i=0;i<STABLE_FRAMES;i++) recent[i]='_';
    int voiced_count = 0;
    const double ENERGY_SILENCE = 1e-5;

    while(!stop_flag){
        int frames = snd_pcm_readi(pcm, inbuf, BUFFER_FRAMES);
        if(frames == -EPIPE){
            snd_pcm_prepare(pcm);
            continue;
        } else if(frames < 0){
            frames = snd_pcm_recover(pcm, frames, 0);
            if(frames < 0) break;
            continue;
        }
        for(int i=0;i<frames;i++){
            double x = inbuf[i] / 32768.0;
            frame[frame_fill++] = x;
            if(frame_fill >= FRAME_SIZE){
                double feat[NUM_BANDS];
                compute_frame_features(frame, bps, feat);
                // energy total approx sum of bands
                double e_total = 0.0;
                for(int b=0;b<NUM_BANDS;b++) e_total += feat[b];
                char cls = '_';
                if(e_total < ENERGY_SILENCE){
                    cls = '_'; // silence
                } else {
                    cls = classify_by_centroids(feat, centroids);
                }
                recent[recent_idx] = cls;
                recent_idx = (recent_idx+1) % STABLE_FRAMES;

                // check majority in recent
                int counts[VOW_COUNT+1]; memset(counts,0,sizeof(counts));
                for(int k=0;k<STABLE_FRAMES;k++){
                    char c = recent[k];
                    if(c == '_') counts[VOW_COUNT]++; // silence bucket
                    else {
                        for(int v=0; v<VOW_COUNT; v++) if(c==VOWELS[v]) counts[v]++;
                    }
                }
                // find best
                int best_i = -1; int best_c = 0;
                for(int v=0; v<VOW_COUNT; v++){
                    if(counts[v] > best_c){ best_c = counts[v]; best_i = v; }
                }
                // if best is strong and not silence, output and then wait for silence
                if(best_i >= 0 && best_c >= (STABLE_FRAMES-1)){
                    // output vowel
                    printf("%c\n", VOWELS[best_i]);
                    fflush(stdout);
                    // wait until silence for 200ms to avoid repeats
                    int silence_frames_needed = (int)(0.2 * SR / HOP_SIZE);
                    int silence_seen = 0;
                    while(!stop_flag && silence_seen < silence_frames_needed){
                        // read next frame
                        int r = snd_pcm_readi(pcm, inbuf, BUFFER_FRAMES);
                        if(r == -EPIPE){ snd_pcm_prepare(pcm); continue; }
                        else if(r < 0){ r = snd_pcm_recover(pcm, r, 0); if(r<0) break; }
                        for(int ii=0; ii<r; ii++){
                            double xx = inbuf[ii]/32768.0;
                            // shift frame buffer
                            memmove(frame, frame + HOP_SIZE, (FRAME_SIZE - HOP_SIZE)*sizeof(double));
                            // append new samples to end
                            for(int s=0;s<HOP_SIZE && ii < r; s++){
                                frame[FRAME_SIZE - HOP_SIZE + s] = inbuf[ii]/32768.0;
                                ii++;
                            }
                            // compute energy quickly
                            double e=0.0;
                            for(int n=0;n<FRAME_SIZE;n++) e += frame[n]*frame[n];
                            e /= FRAME_SIZE;
                            if(e < ENERGY_SILENCE) silence_seen++;
                            else silence_seen = 0;
                        }
                    }
                    // reset recent buffer
                    for(int k=0;k<STABLE_FRAMES;k++) recent[k]='_';
                }

                // hop
                memmove(frame, frame + HOP_SIZE, (FRAME_SIZE - HOP_SIZE)*sizeof(double));
                frame_fill = FRAME_SIZE - HOP_SIZE;
            }
            if(stop_flag) break;
        }
    }

    printf("Beendet.\n");
    snd_pcm_close(pcm);
    for(int v=0; v<VOW_COUNT; v++) if(centroids[v]) free(centroids[v]);
    return 0;
}

