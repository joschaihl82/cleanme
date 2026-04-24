#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

// --- KONSTANTEN UND TYPEN ---
#define MAX_TOKEN_LEN 256
#define MAX_AST_CHILDREN 4
#define MAX_LOCALS 1024
#define MAX_FUNCTIONS 128
#define MAX_ARGS 6

// ----------------------------------------------------------------------
// I. TYPEN-DEFINITIONEN UND FEHLERBEHANDLUNG
// ----------------------------------------------------------------------

typedef enum {
    TYPE_INT,
    TYPE_CHAR,
    TYPE_LONG,
    TYPE_VOID,
    TYPE_ARRAY,
    TYPE_STRUCT,
    TYPE_PTR
} BaseTypeKind;

typedef struct Type {
    BaseTypeKind kind;
    int is_unsigned;
    int pointer_level;
    int array_size;
    struct Type *base_type;
} Type;

// Globale Eingabe und Fehlerbehandlung
static char *current_input;

void error_at(char *loc, char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    int pos = loc - current_input;
    fprintf(stderr, "\n--- COMPILE ERROR ---\n");
    fprintf(stderr, "%s\n", current_input);
    fprintf(stderr, "%*s^ ", pos, "");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n---------------------\n");
    exit(1);
}

// ----------------------------------------------------------------------
// II. LEXER / TOKENIZER
// ----------------------------------------------------------------------

typedef enum {
    TOK_EOF = 0,
    // Schlüsselwörter
    TOK_INT, TOK_CHAR, TOK_LONG, TOK_UNSIGNED, TOK_RETURN, TOK_IF, TOK_ELSE, 
    TOK_WHILE, TOK_FOR, TOK_STRUCT, TOK_VOID,
    // Literale und Bezeichner
    TOK_IDENT, TOK_NUMBER,
    // Symbole
    TOK_SEMI, TOK_COMMA,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE, TOK_LBRACKET, TOK_RBRACKET,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_EQ, TOK_NEQ, TOK_ASSIGN, TOK_LT, TOK_LE, TOK_GT, TOK_GE
} TokenType;

typedef struct Token Token;
struct Token {
    TokenType type;
    char *str;
    long val;
    char *loc;
    Token *next; // Wird nur während des Lexings verwendet
};

Token *tokens_head;
Token *tokens;
int token_idx = 0; // Index in der finalen Token-Array-Liste

// Gibt ein String-Token zurück, falls es ein Schlüsselwort ist
TokenType check_keyword(char *s) {
    if (!strcmp(s, "int"))      return TOK_INT;
    if (!strcmp(s, "char"))     return TOK_CHAR;
    if (!strcmp(s, "long"))     return TOK_LONG;
    if (!strcmp(s, "unsigned")) return TOK_UNSIGNED;
    if (!strcmp(s, "return"))   return TOK_RETURN;
    if (!strcmp(s, "if"))       return TOK_IF;
    if (!strcmp(s, "else"))     return TOK_ELSE;
    if (!strcmp(s, "while"))    return TOK_WHILE;
    if (!strcmp(s, "for"))      return TOK_FOR;
    if (!strcmp(s, "struct"))   return TOK_STRUCT;
    if (!strcmp(s, "void"))     return TOK_VOID;
    return TOK_IDENT;
}

// Tokenisiert den Quellcode und gibt einen Array-Pointer zurück
Token *tokenize(char *p) {
    current_input = p;
    Token head = {0};
    Token *cur = &head;
    
    // Zuerst eine verkettete Liste erstellen
    while (*p) {
        if (isspace(*p)) { p++; continue; }

        if (isdigit(*p)) {
            cur = cur->next = calloc(1, sizeof(Token));
            cur->type = TOK_NUMBER;
            cur->loc = p;
            cur->val = strtol(p, &p, 10);
            continue;
        }

        if (isalpha(*p) || *p == '_') {
            int len = 0;
            char *start = p;
            while (isalnum(p[len]) || p[len] == '_') len++;
            
            cur = cur->next = calloc(1, sizeof(Token));
            cur->loc = start;
            cur->str = strndup(start, len);
            cur->type = check_keyword(cur->str);
            p += len;
            continue;
        }

        // Multi-Zeichen Operatoren
        if (!strncmp(p, "==", 2)) { cur = cur->next = calloc(1, sizeof(Token)); cur->type = TOK_EQ; cur->loc = p; p += 2; }
        else if (!strncmp(p, "!=", 2)) { cur = cur->next = calloc(1, sizeof(Token)); cur->type = TOK_NEQ; cur->loc = p; p += 2; }
        else if (!strncmp(p, "<=", 2)) { cur = cur->next = calloc(1, sizeof(Token)); cur->type = TOK_LE; cur->loc = p; p += 2; }
        else if (!strncmp(p, ">=", 2)) { cur = cur->next = calloc(1, sizeof(Token)); cur->type = TOK_GE; cur->loc = p; p += 2; }
        else if (strchr("+-*/(){};=<>[],", *p)) {
            cur = cur->next = calloc(1, sizeof(Token));
            cur->loc = p;
            
            switch (*p++) {
                case '+': cur->type = TOK_PLUS; break;
                case '-': cur->type = TOK_MINUS; break;
                case '*': cur->type = TOK_STAR; break;
                case '/': cur->type = TOK_SLASH; break;
                case '(': cur->type = TOK_LPAREN; break;
                case ')': cur->type = TOK_RPAREN; break;
                case '{': cur->type = TOK_LBRACE; break;
                case '}': cur->type = TOK_RBRACE; break;
                case ';': cur->type = TOK_SEMI; break;
                case '=': cur->type = TOK_ASSIGN; break;
                case '<': cur->type = TOK_LT; break;
                case '>': cur->type = TOK_GT; break;
                case '[': cur->type = TOK_LBRACKET; break;
                case ']': cur->type = TOK_RBRACKET; break;
                case ',': cur->type = TOK_COMMA; break;
                default: error_at(p - 1, "Unerwartetes Zeichen");
            }
        } else {
            error_at(p, "Ungültiges Token");
        }
    }

    cur = cur->next = calloc(1, sizeof(Token));
    cur->type = TOK_EOF;

    // Zweite Phase: Umwandlung in Array für einfachen Index-Zugriff
    int count = 0;
    for (Token *t = head.next; t; t = t->next) count++;

    Token *token_array = calloc(count, sizeof(Token));
    Token *t = head.next;
    for (int i = 0; i < count; i++) {
        token_array[i] = *t;
        Token *next = t->next;
        // Speichere den Token-String (str) nicht, da er noch gebraucht wird, aber die Token-Struktur selbst kann freigegeben werden
        // Der Einfachheit halber lassen wir die Speicherfreigabe hier weg.
        t = next;
    }
    
    return token_array;
}

// Nächste Token-Operationen
Token *peek(int offset) { return &tokens[token_idx + offset]; }
Token *current_token() { return &tokens[token_idx]; }
Token *consume(TokenType ty) {
    if (current_token()->type != ty) 
        error_at(current_token()->loc, "Erwartetes Token %d, bekam %d ('%s')", 
                 ty, current_token()->type, current_token()->str ? current_token()->str : "");
    return &tokens[token_idx++];
}
Token *consume_ident() {
    if (current_token()->type != TOK_IDENT)
        error_at(current_token()->loc, "Erwarteter Bezeichner");
    return &tokens[token_idx++];
}
int consume_if(TokenType ty) {
    if (current_token()->type == ty) {
        token_idx++;
        return 1;
    }
    return 0;
}

// ----------------------------------------------------------------------
// III. ABSTRAKTER SYNTAXBAUM (AST) & SYMBOLTABELLE
// ----------------------------------------------------------------------

typedef enum {
    AST_PROGRAM,
    AST_FUNC_DECL,
    AST_STMT_COMPOUND, // Block { ... }
    AST_STMT_RETURN,
    AST_STMT_IF,
    AST_STMT_WHILE,
    AST_VAR_DECL,
    AST_EXPR_ASSIGN,
    AST_EXPR_BIN_OP,
    AST_EXPR_FUNCALL,
    AST_EXPR_NUM_LITERAL,
    AST_EXPR_IDENTIFIER,
    AST_EXPR_ADDR,      // &
    AST_EXPR_DEREF      // *
} ASTNodeType;

typedef struct Var {
    char *name;
    Type *type;
    int offset;         // Offset relativ zu RBP
    struct Var *next;   // Für Hash/Listen-Kollisionen
} Var;

typedef struct Function {
    char *name;
    Type *return_type;
    Var *locals;        // Liste der lokalen Variablen
    Var *params[MAX_ARGS]; // Parameter
    int num_params;
    int stack_size;     // Gesamtgröße des Stacks für lokale Variablen
    struct ASTNode *body;
} Function;

// Globaler Speicher für Funktionen
Function *global_functions[MAX_FUNCTIONS];
int func_count = 0;

typedef struct ASTNode {
    ASTNodeType type;
    struct ASTNode *children[MAX_AST_CHILDREN];
    Token *token;
    Type *dtype;
    Function *func_def;
    Var *var_def;
} ASTNode;

ASTNode *new_node(ASTNodeType type, Token *tok) {
    ASTNode *node = calloc(1, sizeof(ASTNode));
    if (!node) { perror("calloc"); exit(1); }
    node->type = type;
    node->token = tok;
    return node;
}

// ----------------------------------------------------------------------
// IV. PARSER
// ----------------------------------------------------------------------

// Forward Deklarationen
ASTNode *parse_program();
ASTNode *parse_function();
ASTNode *parse_statement();
ASTNode *parse_expression();
Type *parse_type_specifier();
ASTNode *parse_assignment();

Type *parse_type_specifier() {
    Type *type = calloc(1, sizeof(Type));
    if (!type) { perror("calloc"); exit(1); }

    int is_unsigned = 0;
    if (consume_if(TOK_UNSIGNED)) is_unsigned = 1;

    if (consume_if(TOK_INT))      type->kind = TYPE_INT;
    else if (consume_if(TOK_CHAR)) type->kind = TYPE_CHAR;
    else if (consume_if(TOK_LONG)) type->kind = TYPE_LONG;
    else if (consume_if(TOK_VOID)) type->kind = TYPE_VOID;
    else error_at(current_token()->loc, "Ungültiger Typ-Spezifizierer");

    type->is_unsigned = is_unsigned;
    
    // Pointer-Levels (int **ptr)
    while (consume_if(TOK_STAR)) {
        type->pointer_level++;
    }
    
    // Arrays: int arr[10]; (Parsing wird hier vereinfacht)
    if (consume_if(TOK_LBRACKET)) {
        Token *size_tok = consume(TOK_NUMBER);
        consume(TOK_RBRACKET);
        type->kind = TYPE_ARRAY;
        type->array_size = size_tok->val;
        // Speichere den Basistyp, der Pointer-Level und is_unsigned enthält
        type->base_type = calloc(1, sizeof(Type));
        memcpy(type->base_type, type, sizeof(Type));
        type->base_type->kind = type->kind; 
        type->base_type->array_size = 0;
    }

    return type;
}

ASTNode *parse_primary() {
    if (consume_if(TOK_LPAREN)) {
        ASTNode *node = parse_expression();
        consume(TOK_RPAREN);
        return node;
    }

    if (current_token()->type == TOK_NUMBER) {
        return new_node(AST_EXPR_NUM_LITERAL, consume(TOK_NUMBER));
    }
    
    if (current_token()->type == TOK_IDENT) {
        Token *tok = consume_ident();
        
        // Funktionsaufruf
        if (consume_if(TOK_LPAREN)) {
            ASTNode *call = new_node(AST_EXPR_FUNCALL, tok);
            int arg_idx = 0;
            if (!consume_if(TOK_RPAREN)) {
                call->children[arg_idx++] = parse_assignment();
                while (consume_if(TOK_COMMA)) {
                    if (arg_idx >= MAX_ARGS) error_at(current_token()->loc, "Zu viele Argumente");
                    call->children[arg_idx++] = parse_assignment();
                }
                consume(TOK_RPAREN);
            }
            return call;
        }

        return new_node(AST_EXPR_IDENTIFIER, tok);
    }

    error_at(current_token()->loc, "Erwartete primäre Expression");
    return NULL;
}

ASTNode *parse_unary() {
    if (consume_if(TOK_PLUS)) return parse_unary();
    if (consume_if(TOK_MINUS)) {
        ASTNode *node = new_node(AST_EXPR_BIN_OP, current_token() - 1); // Minus-Token
        node->children[0] = new_node(AST_EXPR_NUM_LITERAL, NULL); // Linker Operand 0
        node->children[0]->token = calloc(1, sizeof(Token));
        node->children[0]->token->val = 0;
        node->children[1] = parse_unary();
        return node;
    }
    if (consume_if(TOK_STAR)) { // Dereferenzierung: *
        ASTNode *node = new_node(AST_EXPR_DEREF, current_token() - 1);
        node->children[0] = parse_unary();
        return node;
    }
    if (consume_if(TOK_ASSIGN)) { // Adressoperator: &
        ASTNode *node = new_node(AST_EXPR_ADDR, current_token() - 1);
        node->children[0] = parse_unary();
        return node;
    }
    
    return parse_primary();
}

ASTNode *parse_mul() {
    ASTNode *node = parse_unary();
    while (consume_if(TOK_STAR) || consume_if(TOK_SLASH)) {
        ASTNode *op = new_node(AST_EXPR_BIN_OP, current_token() - 1);
        op->children[0] = node;
        op->children[1] = parse_unary();
        node = op;
    }
    return node;
}

ASTNode *parse_add() {
    ASTNode *node = parse_mul();
    while (consume_if(TOK_PLUS) || consume_if(TOK_MINUS)) {
        ASTNode *op = new_node(AST_EXPR_BIN_OP, current_token() - 1);
        op->children[0] = node;
        op->children[1] = parse_mul();
        node = op;
    }
    return node;
}

ASTNode *parse_relational() {
    ASTNode *node = parse_add();
    while (consume_if(TOK_EQ) || consume_if(TOK_NEQ) || consume_if(TOK_LT) || consume_if(TOK_LE) || consume_if(TOK_GT) || consume_if(TOK_GE)) {
        ASTNode *op = new_node(AST_EXPR_BIN_OP, current_token() - 1);
        op->children[0] = node;
        op->children[1] = parse_add();
        node = op;
    }
    return node;
}

ASTNode *parse_assignment() {
    ASTNode *node = parse_relational();
    if (consume_if(TOK_ASSIGN)) {
        ASTNode *op = new_node(AST_EXPR_ASSIGN, current_token() - 1);
        op->children[0] = node;
        op->children[1] = parse_assignment();
        node = op;
    }
    return node;
}

ASTNode *parse_expression() {
    return parse_assignment();
}

// Prüft, ob das nächste Token ein Typ-Schlüsselwort ist
int is_type_keyword() {
    TokenType t = current_token()->type;
    return t == TOK_INT || t == TOK_CHAR || t == TOK_LONG || t == TOK_UNSIGNED || t == TOK_VOID;
}

ASTNode *parse_statement() {
    // 1. Block / Compound Statement
    if (consume_if(TOK_LBRACE)) {
        ASTNode *node = new_node(AST_STMT_COMPOUND, NULL);
        ASTNode **cur_child_ptr = &node->children[0];
        
        while (!consume_if(TOK_RBRACE)) {
            ASTNode *stmt = parse_statement();
            // Erstelle eine verkettete Liste von Statements innerhalb des Blocks
            *cur_child_ptr = stmt;
            cur_child_ptr = &stmt->children[MAX_AST_CHILDREN-1]; // Nutze das letzte Child-Feld als 'next' Zeiger
        }
        return node;
    }

    // 2. Control Flow: IF
    if (consume_if(TOK_IF)) {
        ASTNode *node = new_node(AST_STMT_IF, current_token() - 1);
        consume(TOK_LPAREN);
        node->children[0] = parse_expression(); // Bedingung
        consume(TOK_RPAREN);
        node->children[1] = parse_statement(); // Then-Block
        
        if (consume_if(TOK_ELSE)) {
            node->children[2] = parse_statement(); // Else-Block
        }
        return node;
    }
    
    // 3. Control Flow: WHILE
    if (consume_if(TOK_WHILE)) {
        ASTNode *node = new_node(AST_STMT_WHILE, current_token() - 1);
        consume(TOK_LPAREN);
        node->children[0] = parse_expression(); // Bedingung
        consume(TOK_RPAREN);
        node->children[1] = parse_statement(); // Body
        return node;
    }
    
    // 4. Return Anweisung
    if (consume_if(TOK_RETURN)) {
        ASTNode *node = new_node(AST_STMT_RETURN, current_token() - 1);
        node->children[0] = parse_expression();
        consume(TOK_SEMI);
        return node;
    }
    
    // 5. Variable Deklaration: type ident ('=' expr)? ';'
    if (is_type_keyword()) {
        ASTNode *node = new_node(AST_VAR_DECL, current_token());
        node->dtype = parse_type_specifier();
        node->token = consume_ident();
        
        if (consume_if(TOK_ASSIGN)) {
            node->children[0] = parse_expression();
        }
        consume(TOK_SEMI);
        return node;
    }
    
    // 6. Expression Statement (z.B. a = 10; oder func();)
    ASTNode *node = parse_expression();
    consume(TOK_SEMI);
    return node;
}

// Hilfsfunktion: Fügt eine Funktionsdefinition zu unserer globalen Liste hinzu
void register_function(Function *func) {
    if (func_count >= MAX_FUNCTIONS) error_at(current_input, "Zu viele Funktionen");
    global_functions[func_count++] = func;
}

ASTNode *parse_function() {
    ASTNode *node = new_node(AST_FUNC_DECL, current_token());
    Function *func = calloc(1, sizeof(Function));
    node->func_def = func;
    
    // Rückgabetyp parsen
    func->return_type = parse_type_specifier();
    
    // Funktionsname parsen
    Token *func_name_tok = consume_ident();
    func->name = func_name_tok->str;
    
    consume(TOK_LPAREN);
    // Parameter parsen: (type ident, type ident, ...)
    int param_idx = 0;
    if (!consume_if(TOK_RPAREN)) {
        if (!is_type_keyword()) error_at(current_token()->loc, "Erwarteter Parameter-Typ");
        
        // Erster Parameter
        Type *param_type = parse_type_specifier();
        Token *param_name_tok = consume_ident();
        
        func->params[param_idx] = calloc(1, sizeof(Var));
        func->params[param_idx]->name = param_name_tok->str;
        func->params[param_idx]->type = param_type;
        param_idx++;
        
        while (consume_if(TOK_COMMA)) {
            if (param_idx >= MAX_ARGS) error_at(current_token()->loc, "Zu viele Parameter");
            param_type = parse_type_specifier();
            param_name_tok = consume_ident();
            
            func->params[param_idx] = calloc(1, sizeof(Var));
            func->params[param_idx]->name = param_name_tok->str;
            func->params[param_idx]->type = param_type;
            param_idx++;
        }
        
        consume(TOK_RPAREN);
    }
    func->num_params = param_idx;
    
    consume(TOK_LBRACE);
    // Funktionskörper parsen (muss ein Compound Statement sein)
    node->children[0] = parse_statement();
    
    register_function(func);
    return node;
}

ASTNode *parse_program() {
    ASTNode *program = new_node(AST_PROGRAM, NULL);
    ASTNode **cur_child_ptr = &program->children[0];
    
    // Parsen Sie alle Funktionsdeklarationen bis zum EOF
    while (current_token()->type != TOK_EOF) {
        ASTNode *func_node = parse_function();
        // Verkettete Liste von Funktionen im AST_PROGRAM-Knoten
        *cur_child_ptr = func_node;
        cur_child_ptr = &func_node->children[MAX_AST_CHILDREN-1]; 
    }
    
    return program;
}

// ----------------------------------------------------------------------
// V. SEMANTISCHE ANALYSE (Symboltabelle und Typ-Prüfung)
// ----------------------------------------------------------------------

Var *current_locals; 
int stack_offset;
Function *current_function;

Var *add_local_var(char *name, Type *type) {
    Var *var = calloc(1, sizeof(Var));
    var->name = name;
    var->type = type;
    
    int size = (type->pointer_level > 0 || type->kind == TYPE_LONG) ? 8 : (type->kind == TYPE_CHAR ? 1 : 4);

    // Array-Größe hinzufügen
    if (type->kind == TYPE_ARRAY) {
        size = type->array_size * get_type_size(type->base_type);
    }

    // Stack-Ausrichtung auf 8 Byte sicherstellen (zur Vereinfachung)
    stack_offset = (stack_offset + size + 7) / 8 * 8;
    
    var->offset = stack_offset; // Lokale Variablen sind -offset(rbp)
    var->next = current_locals;
    current_locals = var;
    return var;
}

// Sucht eine Variable oder einen Parameter anhand des Namens
Var *find_var(char *name, Function *func) {
    // 1. Lokale Variablen
    for (Var *v = func->locals; v; v = v->next) {
        if (!strcmp(name, v->name)) return v;
    }
    // 2. Parameter
    for (int i = 0; i < func->num_params; i++) {
        if (!strcmp(name, func->params[i]->name)) return func->params[i];
    }
    return NULL;
}

int get_type_size(Type *type) {
    if (type->pointer_level > 0) return 8; 
    switch (type->kind) {
        case TYPE_LONG: return 8;
        case TYPE_INT: return 4;
        case TYPE_CHAR: return 1;
        case TYPE_ARRAY: return type->array_size * get_type_size(type->base_type);
        default: return 8;
    }
}

// Rekursiver Typ-Checker und Symbol-Resolver
void semantic_check(ASTNode *node) {
    if (!node) return;

    switch (node->type) {
        case AST_PROGRAM:
            // Verarbeite alle Funktionen in der verketteten Liste
            for (ASTNode *func_node = node->children[0]; func_node; func_node = func_node->children[MAX_AST_CHILDREN-1]) {
                semantic_check(func_node);
            }
            break;

        case AST_FUNC_DECL:
            current_function = node->func_def;
            current_locals = NULL;
            stack_offset = 0;
            
            // Parameter zur Symboltabelle hinzufügen (vom Stack nach RBP)
            // Parameter haben keinen negativen Offset, sondern werden durch Register übergeben
            for (int i = 0; i < current_function->num_params; i++) {
                current_function->params[i] = add_local_var(current_function->params[i]->name, current_function->params[i]->type);
            }
            
            semantic_check(node->children[0]); // Funktionskörper (Compound Stmt)
            
            // Speichere die Gesamtgröße des Stacks für lokale Variablen und Parameter-Kopien
            current_function->stack_size = stack_offset;
            current_function->locals = current_locals; // Enthält Parameter und lokale Variablen
            break;

        case AST_STMT_COMPOUND:
            // Verarbeite alle Statements in der verketteten Liste
            for (ASTNode *stmt = node->children[0]; stmt; stmt = stmt->children[MAX_AST_CHILDREN-1]) {
                semantic_check(stmt);
            }
            break;

        case AST_VAR_DECL: {
            char *var_name = node->token->str;
            node->var_def = add_local_var(var_name, node->dtype);
            
            if (node->children[0]) {
                semantic_check(node->children[0]);
            }
            break;
        }

        case AST_EXPR_IDENTIFIER: {
            Var *var = find_var(node->token->str, current_function);
            if (!var) {
                error_at(node->token->loc, "Unbekannte Variable/Parameter: %s", node->token->str);
            }
            node->var_def = var;
            node->dtype = var->type;
            break;
        }
        
        case AST_STMT_IF:
        case AST_STMT_WHILE:
        case AST_STMT_RETURN:
        case AST_EXPR_BIN_OP:
        case AST_EXPR_ASSIGN:
        case AST_EXPR_ADDR:
        case AST_EXPR_DEREF:
            semantic_check(node->children[0]);
            if (node->children[1]) semantic_check(node->children[1]);
            if (node->children[2]) semantic_check(node->children[2]);
            // Vereinfachte Typ-Einstellung (realer Compiler bräuchte Typprüfung)
            if (node->type == AST_EXPR_BIN_OP || node->type == AST_EXPR_ASSIGN) {
                node->dtype = node->children[0]->dtype;
            } else if (node->type == AST_EXPR_DEREF) {
                node->dtype = node->children[0]->dtype->base_type;
                if (!node->dtype) error_at(node->token->loc, "Dereferenzierung eines Nicht-Pointers");
            } else if (node->type == AST_EXPR_ADDR) {
                // Erstelle einen Pointer-Typ zum Typ des Kindes
                node->dtype = calloc(1, sizeof(Type));
                node->dtype->kind = TYPE_PTR;
                node->dtype->pointer_level = 1;
                node->dtype->base_type = node->children[0]->dtype;
            }
            break;
            
        case AST_EXPR_FUNCALL:
            // Argumente prüfen
            for (int i = 0; i < MAX_AST_CHILDREN; i++) {
                if (node->children[i]) semantic_check(node->children[i]);
            }
            // Annahme: Alle Funktionen geben int zurück
            node->dtype = calloc(1, sizeof(Type));
            node->dtype->kind = TYPE_INT;
            break;
            
        case AST_EXPR_NUM_LITERAL:
            node->dtype = calloc(1, sizeof(Type));
            node->dtype->kind = TYPE_INT;
            break;

        default:
            break;
    }
}

// ----------------------------------------------------------------------
// VI. CODE GENERATOR (x64 Assembly)
// ----------------------------------------------------------------------

int label_counter = 0;
#define LABEL_GEN() (label_counter++)
char *arg_reg_64[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};

// Gibt die Adresse (L-Value) einer Variablen/Dereferenzierung auf den Stack
void codegen_addr(ASTNode *node) {
    if (node->type == AST_EXPR_IDENTIFIER) {
        printf("  ; Adresse von %s\n", node->var_def->name);
        printf("  mov rax, rbp\n");
        printf("  sub rax, %d\n", node->var_def->offset);
        printf("  push rax\n");
        return;
    }
    if (node->type == AST_EXPR_DEREF) {
        // Die Adresse ist das Ergebnis der Dereferenzierungs-Expression (*p).
        // z.B.: für **p, generiert codegen_expr(p) die Adresse von *p.
        codegen_expr(node->children[0]);
        return;
    }
    error_at(node->token ? node->token->loc : current_input, "Der linke Operand ist kein L-Value (Adresse)");
}

// Lädt den Wert vom Stack in RAX und pusht ihn zurück
void codegen_load(Type *type) {
    printf("  pop rax\n");
    
    int size = get_type_size(type);

    if (size == 1) { // char
        printf("  movsx rax, byte ptr [rax]\n");
    } else if (size == 4) { // int
        printf("  movsx rax, dword ptr [rax]\n");
    } else { // long/ptr
        printf("  mov rax, [rax]\n");
    }
    printf("  push rax\n");
}

// Speichert den Wert in RDI an der Adresse in RAX
void codegen_store(Type *type) {
    printf("  pop rdi\n"); // Wert zu speichern (R-Value)
    printf("  pop rax\n"); // Adresse (L-Value)
    
    int size = get_type_size(type);

    if (size == 1) {
        printf("  mov [rax], dil\n"); // char (nur unteres Byte von RDI)
    } else if (size == 4) {
        printf("  mov [rax], edi\n"); // int (unteres D-Word von RDI)
    } else {
        printf("  mov [rax], rdi\n"); // long/ptr
    }
    printf("  push rdi\n");
}

// Generiert Code für einen Ausdruck
void codegen_expr(ASTNode *node) {
    switch (node->type) {
        case AST_EXPR_NUM_LITERAL:
            printf("  mov rax, %ld\n", node->token->val);
            printf("  push rax\n");
            return;
            
        case AST_EXPR_IDENTIFIER:
            // Variable/Parameter: Lade die Adresse, lade den Wert, push den Wert
            codegen_addr(node);
            codegen_load(node->dtype);
            return;
            
        case AST_EXPR_ADDR:
            codegen_addr(node->children[0]);
            return;
            
        case AST_EXPR_DEREF:
            codegen_expr(node->children[0]); // Generiert die Adresse
            codegen_load(node->dtype);       // Lade den Wert an dieser Adresse
            return;
            
        case AST_EXPR_ASSIGN:
            // Rechte Seite generieren (R-Value)
            codegen_expr(node->children[1]); 
            // Linke Seite Adresse generieren (L-Value)
            codegen_addr(node->children[0]); 
            // Speichern
            codegen_store(node->children[0]->dtype);
            return;

        case AST_EXPR_FUNCALL: {
            // Argumente auf dem Stack pushen (von rechts nach links für C-Konvention, aber hier vereinfacht)
            int num_args = 0;
            for (int i = 0; i < MAX_ARGS; i++) {
                if (node->children[i]) num_args++;
            }
            
            // Argumente generieren und in Registern ablegen (RDI, RSI, RDX, ...)
            for (int i = 0; i < num_args; i++) {
                codegen_expr(node->children[i]); // Ergebnis auf Stack
                printf("  pop %s\n", arg_reg_64[i]); // Argument in Register verschieben
            }

            // Call
            printf("  call %s\n", node->token->str);
            printf("  push rax\n"); // Ergebnis (im RAX) auf den Stack pushen
            return;
        }

        case AST_EXPR_BIN_OP:
            codegen_expr(node->children[0]); 
            codegen_expr(node->children[1]); 
            
            printf("  pop rdi\n"); // Rechter Operand
            printf("  pop rax\n"); // Linker Operand

            if (node->token->type == TOK_PLUS) printf("  add rax, rdi\n");
            else if (node->token->type == TOK_MINUS) printf("  sub rax, rdi\n");
            else if (node->token->type == TOK_STAR) printf("  imul rax, rdi\n");
            else if (node->token->type == TOK_SLASH) {
                printf("  cqo\n"); printf("  idiv rdi\n");
            }
            // Vergleiche setzen AL auf 0 oder 1, dann movzb auf RAX
            else if (node->token->type == TOK_EQ) { printf("  cmp rax, rdi\n"); printf("  sete al\n"); printf("  movzb rax, al\n"); }
            else if (node->token->type == TOK_NEQ) { printf("  cmp rax, rdi\n"); printf("  setne al\n"); printf("  movzb rax, al\n"); }
            else if (node->token->type == TOK_LT) { printf("  cmp rax, rdi\n"); printf("  setl al\n"); printf("  movzb rax, al\n"); }
            else if (node->token->type == TOK_LE) { printf("  cmp rax, rdi\n"); printf("  setle al\n"); printf("  movzb rax, al\n"); }
            else if (node->token->type == TOK_GT) { printf("  cmp rax, rdi\n"); printf("  setg al\n"); printf("  movzb rax, al\n"); }
            else if (node->token->type == TOK_GE) { printf("  cmp rax, rdi\n"); printf("  setge al\n"); printf("  movzb rax, al\n"); }
            
            printf("  push rax\n");
            return;

        default:
            error_at(current_token()->loc, "CodeGen Fehler: Unbekannter Expression-Knoten %d", node->type);
            exit(1);
    }
}

// Generiert Code für ein Statement
void codegen_stmt(ASTNode *node) {
    if (!node) return;

    switch (node->type) {
        case AST_STMT_COMPOUND:
            for (ASTNode *stmt = node->children[0]; stmt; stmt = stmt->children[MAX_AST_CHILDREN-1]) {
                codegen_stmt(stmt);
            }
            break;

        case AST_VAR_DECL:
            // Wenn initialisiert, generiere die Zuweisung
            if (node->children[0]) {
                // Generiere Zuweisungs-AST-Knoten temporär
                ASTNode *assign_node = new_node(AST_EXPR_ASSIGN, NULL);
                ASTNode *ident_node = new_node(AST_EXPR_IDENTIFIER, node->token);
                ident_node->var_def = node->var_def;
                ident_node->dtype = node->var_def->type;
                
                assign_node->children[0] = ident_node;
                assign_node->children[1] = node->children[0];
                
                codegen_expr(assign_node);
                // Ergebnis verwerfen
                printf("  add rsp, 8\n"); 
            }
            break;

        case AST_STMT_RETURN:
            codegen_expr(node->children[0]);
            printf("  pop rax\n"); // Der Wert zum Zurückgeben
            printf("  jmp .L.return.%s\n", current_function->name); // Springe zum Epilog
            break;
            
        case AST_STMT_IF: {
            int label_else = LABEL_GEN();
            int label_end = LABEL_GEN();
            
            codegen_expr(node->children[0]); // Bedingung
            printf("  pop rax\n");
            printf("  cmp rax, 0\n");
            
            if (node->children[2]) {
                // IF mit ELSE
                printf("  je .L%d\n", label_else); // Springe zu ELSE, wenn Bedingung falsch
                codegen_stmt(node->children[1]); // THEN-Block
                printf("  jmp .L%d\n", label_end);
                printf(".L%d:\n", label_else);
                codegen_stmt(node->children[2]); // ELSE-Block
            } else {
                // IF ohne ELSE
                printf("  je .L%d\n", label_end); // Springe zu END, wenn Bedingung falsch
                codegen_stmt(node->children[1]); // THEN-Block
            }
            printf(".L%d:\n", label_end);
            break;
        }
        
        case AST_STMT_WHILE: {
            int label_begin = LABEL_GEN();
            int label_end = LABEL_GEN();
            
            printf(".L%d:\n", label_begin); // Schleifenanfang
            
            codegen_expr(node->children[0]); // Bedingung
            printf("  pop rax\n");
            printf("  cmp rax, 0\n");
            printf("  je .L%d\n", label_end); // Springe zu END, wenn Bedingung falsch
            
            codegen_stmt(node->children[1]); // Body
            printf("  jmp .L%d\n", label_begin);
            
            printf(".L%d:\n", label_end); // Schleifenende
            break;
        }

        default:
            // Expression-Statements (z.B. a = 5;)
            codegen_expr(node);
            printf("  add rsp, 8\n"); // Ergebnis verwerfen
            break;
    }
}

// Generiert den gesamten x64-Assembler-Code
void codegen_program(ASTNode *node) {
    if (node->type != AST_PROGRAM) return;

    printf("section .text\n");
    printf("  global main\n"); // Wir verwenden "main" für normalen C-Linker

    // Generiere den Code für jede Funktion
    for (ASTNode *func_node = node->children[0]; func_node; func_node = func_node->children[MAX_AST_CHILDREN-1]) {
        Function *func = func_node->func_def;
        
        printf("\n; --- Function: %s ---\n", func->name);
        printf("%s:\n", func->name); 
        
        // Prolog
        printf("  push rbp\n");
        printf("  mov rbp, rsp\n");
        
        // Platz für lokale Variablen reservieren (Stack Alignment)
        int aligned_stack_size = (func->stack_size + 15) & ~15;
        printf("  sub rsp, %d\n", aligned_stack_size); 

        // Parameter-Speicherung (Register -> Stack)
        for (int i = 0; i < func->num_params; i++) {
            Var *param = func->locals;
            // Da Parameter als lokale Variablen gespeichert werden, suchen wir den i-ten Parameter
            for (Var *v = func->locals; v; v = v->next) {
                // Dies ist unsauber, da wir die Reihenfolge des Hinzufügens kennen müssten.
                // Zur Vereinfachung: wir speichern die ersten N Variablen als Parameter-Kopien
                if (v->offset == func->params[i]->offset) {
                    printf("  ; Speichere Parameter %d (%s)\n", i, v->name);
                    printf("  mov [rbp-%d], %s\n", v->offset, arg_reg_64[i]);
                    break;
                }
            }
        }
        
        // Funktionskörper
        codegen_stmt(func_node->children[0]);
        
        // Epilog/Return-Label
        printf(".L.return.%s:\n", func->name);
        printf("  mov rsp, rbp\n");
        printf("  pop rbp\n");
        printf("  ret\n"); 
    }
}


// --- MAIN FUNKTION ---

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s \"<code>\"\n", argv[0]);
        return 1;
    }

    // 1. Lexing
    tokens = tokenize(argv[1]);
    
    // 2. Parsing und AST-Erstellung
    ASTNode *root = parse_program();
    
    // 3. Semantische Analyse (Typen, Variablen, Offsets)
    semantic_check(root);
    
    // 4. Code-Generierung (x64 Assembly)
    codegen_program(root);
    
    return 0;
}