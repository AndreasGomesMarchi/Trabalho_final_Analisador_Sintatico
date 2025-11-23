#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "declaracoes.h"
#include "lexico.h"     // se precisar de nextToken()
#include "sintatico.h"  // currentToken, CasaToken(), Parser, etc

/* ---------- Funções para Declarações e Tipos (SER HUMANO 2) ---------- */
/* Assumimos que 'Token' tem campos: int type; char *lexeme; int line; */
/* Assumimos que os tokens do lexer incluem: VAR_TOK, ID, COLON, COMMA,
   INTEGER_TOK, REAL_TOK, SEMICOLON (ou SEMICOLON), END, etc.
   Também assumimos a estrutura Parser: typedef struct { const Token *toks; int i, n; } Parser;
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* helper: pega o token corrente */
const Token *cur(Parser *p){
    if (!p) return NULL;
    if (p->i < 0) return NULL;
    if (p->i >= p->n) return &p->toks[p->n-1]; /* último é END */
    return &p->toks[p->i];
}

/* helper: avança para próximo token (se houver) */
void advance(Parser *p){
    if (p->i < p->n - 1) p->i++;
}

/* match == CasaToken do enunciado; imprime erro e sai se não bater */
void match(Parser *p, int expected){
    const Token *t = cur(p);
    if (!t) {
        fprintf(stderr, "0:fim de arquivo não esperado.\n");
        exit(EXIT_FAILURE);
    }
    if (t->type == expected){
        /* aceita */
        advance(p);
        return;
    } else {
        if (t->type == END_FILE) {
            /* fim de arquivo inesperado */
            fprintf(stderr, "%d:fim de arquivo não esperado.\n", t->line);
            exit(EXIT_FAILURE);
        } else {
            /* token diferente do esperado */
            const char *lex = t->lexeme ? t->lexeme : token_name(t->type);
            fprintf(stderr, "%d:token nao esperado [%s].\n", t->line, lex);
            exit(EXIT_FAILURE);
        }
    }
}

/* Declaração: <lista_identificadores> : <tipo> */
/* imprime a regra utilizada para suporte ao item 3 (sequência de regras) */
void declaracao_de_variaveis(Parser *p);

/* lista_identificadores -> identificador { , identificador } */
void lista_identificadores(Parser *p);

/* tipo -> integer | real */
void tipo(Parser *p);

/* parte_de_declaracoes_de_variaveis ::= { var <decl> {; <decl>} ; } */
/* Observação: o enunciado usa chaves para opcionalidade; aqui implementamos:
     - se não houver 'var' nada é consumido (é opcional);
     - se houver, lemos uma ou mais declarações separadas por ';'
*/
void parte_de_declaracoes_de_variaveis(Parser *p){
    const Token *t = cur(p);
    if (!t) return;

    /* se não houver 'var', parte de declarações é vazia */
    if (t->type != VAR_TOK){
        /* nada a fazer */
        return;
    }

    /* encontrou 'var' */
    printf("<parte_de_declaracoes_de_variaveis> ::= var <declaracao_de_variaveis> { ; <declaracao_de_variaveis> } ;\n");
    match(p, VAR_TOK);

    /* ao menos uma declaração obrigatória após var */
    declaracao_de_variaveis(p);

    /* zero ou mais ; declaracao_de_variaveis */
    while (cur(p) && cur(p)->type == SEMICOLON){
        match(p, SEMICOLON);
        /* importante: permitir que a lista termine com ; antes do begin:
           se o próximo token for BEGIN_TOK, então o último ';' é o que fecha,
           e não há outra declaracao. Como a gramática pede um ';' após as decl,
           nós permitimos ';' antes de seguir.
        */
        if (cur(p)->type == BEGIN_TOK) {
            /* se o ; foi apenas o terminador final, saímos do loop */
            break;
        }
        /* caso contrário, espera-se outra declaração */
        if (cur(p)->type == ID) {
            declaracao_de_variaveis(p);
        } else {
            /* token inesperado depois do ';' */
            const Token *errt = cur(p);
            if (errt->type == END_FILE) {
                fprintf(stderr, "%d:fim de arquivo não esperado.\n", errt->line);
                exit(EXIT_FAILURE);
            } else {
                const char *lex = errt->lexeme ? errt->lexeme : token_name(errt->type);
                fprintf(stderr, "%d:token nao esperado [%s].\n", errt->line, lex);
                exit(EXIT_FAILURE);
            }
        }
    }

    /* Se a gramática exige um ';' final após o bloco de declarações, garante:
       (muitos autores permitem ou não; ajusta conforme o que seu infraestrutura espera).
       Aqui apenas aceitamos se o próximo token for ';' (já tratado no loop) ou não.
    */
}

/* Implementações */
void declaracao_de_variaveis(Parser *p){
    printf("<declaracao_de_variaveis> ::= <lista_de_identificadores> : <tipo>\n");
    lista_identificadores(p);
    match(p, COLON);
    tipo(p);
}

/* lista_identificadores ::= identificador { , identificador } */
void lista_identificadores(Parser *p){
    printf("<lista_de_identificadores> ::= <identificador> { , <identificador> }\n");
    const Token *t = cur(p);
    if (!t) {
        fprintf(stderr, "0:fim de arquivo não esperado.\n");
        exit(EXIT_FAILURE);
    }
    if (t->type != ID){
        if (t->type == END_FILE) {
            fprintf(stderr, "%d:fim de arquivo não esperado.\n", t->line);
        } else {
            const char *lex = t->lexeme ? t->lexeme : token_name(t->type);
            fprintf(stderr, "%d:token nao esperado [%s].\n", t->line, lex);
        }
        exit(EXIT_FAILURE);
    }
    /* primeiro identificador */
    match(p, ID);

    /* demais identificadores separados por vírgula */
    while (cur(p) && cur(p)->type == COMMA){
        match(p, COMMA);
        if (cur(p)->type != ID){
            const Token *errt = cur(p);
            if (errt->type == END_FILE) {
                fprintf(stderr, "%d:fim de arquivo não esperado.\n", errt->line);
            } else {
                const char *lex = errt->lexeme ? errt->lexeme : token_name(errt->type);
                fprintf(stderr, "%d:token nao esperado [%s].\n", errt->line, lex);
            }
            exit(EXIT_FAILURE);
        }
        match(p, ID);
    }
}

/* tipo ::= integer | real */
void tipo(Parser *p){
    printf("<tipo> ::= integer | real\n");
    const Token *t = cur(p);
    if (!t) {
        fprintf(stderr, "0:fim de arquivo não esperado.\n");
        exit(EXIT_FAILURE);
    }
    if (t->type == INTEGER_TOK){
        match(p, INTEGER_TOK);
    } else if (t->type == REAL_TOK){
        match(p, REAL_TOK);
    } else {
        if (t->type == END_FILE) {
            fprintf(stderr, "%d:fim de arquivo não esperado.\n", t->line);
        } else {
            const char *lex = t->lexeme ? t->lexeme : token_name(t->type);
            fprintf(stderr, "%d:token nao esperado [%s].\n", t->line, lex);
        }
        exit(EXIT_FAILURE);
    }
}
