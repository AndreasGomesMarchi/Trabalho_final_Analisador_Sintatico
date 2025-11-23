#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "lexico.h"
#include "sintatico.h"
#include "declaracoes.h"

static const char *input;
static int current_line = 1;
static TokenVec tokens;   // vetor de tokens
static int pos = 0;       // posição atual
static Token current_token;

/* ---------- Parser helpers (opera sobre Parser definido em sintatico.h) ---------- */

static const Token *cur(const Parser *p) {
    if (!p || !p->toks) return NULL;
    if (p->i < 0) return NULL;
    if (p->i >= p->n) return &p->toks[p->n-1]; /* último token (END_FILE) */
    return &p->toks[p->i];
}

static void advance(Parser *p) {
    if (!p) return;
    if (p->i < p->n - 1) p->i++;
}

/* CasaToken / match: verifica token esperado; em caso de erro imprime mensagem e sai */
static void match(Parser *p, int expected) {
    const Token *t = cur(p);
    if (!t) {
        fprintf(stderr, "0:fim de arquivo não esperado.\n");
        exit(EXIT_FAILURE);
    }
    if (t->type == expected) {
        advance(p);
        return;
    } else {
        if (t->type == END_FILE) {
            fprintf(stderr, "%d:fim de arquivo não esperado.\n", t->line);
            exit(EXIT_FAILURE);
        } else {
            const char *lex = t->lexeme ? t->lexeme : token_name(t->type);
            fprintf(stderr, "%d:token nao esperado [%s].\n", t->line, lex);
            exit(EXIT_FAILURE);
        }
    }
}

/* expect é sinônimo semântico de match (chamamos match internamente) */
static void expect(Parser *p, int expected) {
    match(p, expected);
}

/* ---------- Prototypes dos não-terminais que este arquivo implementa ---------- */
/* Note: declaracoes.* implementa as funções relacionadas a var/declarações e
   espera receber Parser * (assinatura definida em declaracoes.c). */

static void programa(Parser *p);
static void bloco(Parser *p);
static void comando_composto(Parser *p);

/* ---------- Implementações dos não-terminais (usando Parser *) ---------- */

/* programa ::= program <identificador> ; <bloco> . */
static void programa(Parser *p) {
    /* imprimir regra (opcional): */
    printf("<programa> ::= program <identificador> ; <bloco> .\n");
    expect(p, PROGRAM_TOK);
    expect(p, ID);
    expect(p, SEMICOLON);
    bloco(p);
    expect(p, DOT);
}

/* bloco ::= <parte_de_declaracoes_de_variaveis> <comando_composto> */
static void bloco(Parser *p) {
    /* delega para o módulo de declarações */
    parte_de_declaracoes_de_variaveis(p);
    comando_composto(p);
}

/* comando_composto ::= begin <comando> ; { <comando> ; } end
   Implementação mínima para avançar: aqui chamamos stubs básicos para
   que estrutura funcione. O ideal é que Ser Humano 3 implemente comando(). */
static void comando_composto(Parser *p) {
    printf("<comando_composto> ::= begin <comando> ; { <comando> ; } end\n");
    expect(p, BEGIN_TOK);

    /* Para não quebrar, implementamos um loop simples que aceita zero ou mais tokens
       até encontrar END_TOK. Essas verificações básicas permitem testar se a
       parte de declarações funciona. Idealmente aqui chamaria `comando(p)`. */

    /* Se o próximo token for END_TOK, aceitamos bloco vazio. */
    if (cur(p) && cur(p)->type == END_TOK) {
        expect(p, END_TOK);
        return;
    }

    /* Caso genérico: consumir tokens até encontrar END_TOK.
       Isso é TEMPORÁRIO — substitua por análise real de comandos. */
    while (cur(p) && cur(p)->type != END_TOK && cur(p)->type != END_FILE) {
        /* como placeholder, apenas avança de forma segura */
        advance(p);
    }

    /* fechar bloco */
    expect(p, END_TOK);
}

/* ---------- Função pública para iniciar parsing (conforme sintatico.h) ---------- */
/* parse_program recebe um TokenVec (produzido por tokenize_to_vector) e usa Parser */
void parse_program(const TokenVec *v) {
    if (!v) return;
    Parser p;
    p.toks = v->data;
    p.i = 0;
    p.n = v->size;

    /* garantir que último token seja END_FILE; se não, coisas podem falhar */
    if (p.n <= 0) {
        fprintf(stderr, "0:fim de arquivo não esperado.\n");
        exit(EXIT_FAILURE);
    }

    /* chama o não-terminal inicial */
    programa(&p);
}
