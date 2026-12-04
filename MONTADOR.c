// MONTADOR (Assembler de 2 passagens):
// Le um arquivo em Assembly (.asm), mapeia os rotulos (labels),
// traduz as instrucoes para opcodes numericos e gera um arquivo objeto (.obj)
// dividido nas secoes DEFINICOES, USO (referencias externas) e CODIGO.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char label[20];
    int endereco;
} tabela_simbolos;

typedef struct {
    int opcode;
    int op1;
    int op2;
    int op3;
} instrucao_obj;

// Tabela de Definições: rótulos declarados neste arquivo 
static tabela_simbolos tab_simbolos[100];
static int tam_simbolos = 0;

// Tabela de Uso: rótulos externos (para o ligador)
static tabela_simbolos tab_uso[100];
static int tam_uso = 0;

static instrucao_obj codigo_gerado[256];
static int tam_codigo = 0;

// Busca um label na tabela de definições e retorna seu endereço, ou -1 se não encontrado
//usado na função le_codigo()
static int busca_label(char nome[], int linha_pc) {
    for (int i = 0; i < tam_simbolos; i++) {
        if (strcmp(tab_simbolos[i].label, nome) == 0) {
            return tab_simbolos[i].endereco;
        }
    }

    strcpy(tab_uso[tam_uso].label, nome);
    tab_uso[tam_uso].endereco = linha_pc;
    tam_uso++;
    return -1;
}

// -----------------------------------------------------------------------------------------------
// PASSO 1: Lê o arquivo Assembly (.asm) e monta a tabela de símbolos (labels) e o código numérico

static void le_codigo(char arquivo_entrada[]) {

    FILE *assembly = fopen(arquivo_entrada, "r");
    char linha[200];
    int pc = 0;
    char label[20];
    char primeira_palavra[20];

    if (assembly == NULL) {
        printf("Erro: Nao foi possivel abrir o arquivo '%s'.\n", arquivo_entrada);
        exit(1);
    }

    // Lê o arquivo linha por linha, ignorando comentários e espaços em branco
    // Se achar um label, adiciona na tabela de símbolos com o endereço atual (pc)
    while (fgets(linha, sizeof(linha), assembly) != NULL) {

        if (sscanf(linha, "%s", primeira_palavra) != 1) { //sscanf retorna se conseguiu ler
            continue;
        }

        if (primeira_palavra[0] == '/') { //ignora comentários
            continue;
        }

        if (strchr(linha, ':') != NULL) { //se houver um label ":", adiciona na tabela de símbolos
            sscanf(linha, " %[^: \t\r\n]", label);
            strcpy(tab_simbolos[tam_simbolos].label, label);
            tab_simbolos[tam_simbolos].endereco = pc;
            tam_simbolos++;
            continue;
        }

        //instrução = +linha
        if (strcmp(primeira_palavra, "add") == 0 ||
            strcmp(primeira_palavra, "sub") == 0 ||
            strcmp(primeira_palavra, "mul") == 0 ||
            strcmp(primeira_palavra, "div") == 0 ||
            strcmp(primeira_palavra, "mv") == 0 ||
            strcmp(primeira_palavra, "st") == 0 ||
            strcmp(primeira_palavra, "br") == 0 ||
            strcmp(primeira_palavra, "beq") == 0 ||
            strcmp(primeira_palavra, "bgt") == 0 ||
            strcmp(primeira_palavra, "blt") == 0 ||
            strcmp(primeira_palavra, "in") == 0 ||
            strcmp(primeira_palavra, "out") == 0 ||
            strcmp(primeira_palavra, "stp") == 0) {
            pc++;
        } else {
            printf("ERRO DE SINTAXE (Etapa 1): Comando '%s' desconhecido!\n", primeira_palavra);
            exit(1);
        }
    }

    fclose(assembly);
}

static void gera_objeto(char arquivo_entrada[], char arquivo_saida[]) {

    FILE *entrada = fopen(arquivo_entrada, "r");
    FILE *saida = fopen(arquivo_saida, "w");

    if (entrada == NULL || saida == NULL) {
        printf("Erro ao abrir arquivos na Etapa 2.\n");
        exit(1);
    }

    char linha[200];
    char opcode[20];
    char oplabel[20];

    while (fgets(linha, sizeof(linha), entrada) != NULL) {
        if (sscanf(linha, "%s", opcode) != 1) {
            continue;
        }

        if (opcode[0] == '/' || strchr(linha, ':') != NULL) {
            continue;
        }

        int codigo_numerico = -1; 
        int op1 = 0, op2 = 0, op3 = 0;
        strcpy(oplabel, ""); 

        if (strcmp(opcode, "add") == 0) {
            codigo_numerico = 0;
            sscanf(linha, "%s %d %d", opcode, &op1, &op2);
        }
        else if (strcmp(opcode, "sub") == 0) {
            codigo_numerico = 1;
            sscanf(linha, "%s %d %d", opcode, &op1, &op2);
        }
        else if (strcmp(opcode, "mul") == 0) {
            codigo_numerico = 2;
            sscanf(linha, "%s %d %d", opcode, &op1, &op2);
        }
        else if (strcmp(opcode, "div") == 0) {
            codigo_numerico = 3;
            sscanf(linha, "%s %d %d", opcode, &op1, &op2);
        }
        else if (strcmp(opcode, "mv") == 0) {
            codigo_numerico = 4;
            sscanf(linha, "%s %d %d", opcode, &op1, &op2);
        }
        else if (strcmp(opcode, "st") == 0) {
            codigo_numerico = 5;
            sscanf(linha, "%s %d %d", opcode, &op1, &op2);
        }
        else if (strcmp(opcode, "br") == 0) {
            codigo_numerico = 6;
            sscanf(linha, "%s %s", opcode, oplabel);
            op1 = busca_label(oplabel, tam_codigo);
        }
        else if (strcmp(opcode, "beq") == 0) {
            codigo_numerico = 7;
            sscanf(linha, "%s %d %d %s", opcode, &op1, &op2, oplabel);
            op3 = busca_label(oplabel, tam_codigo);
        }
        else if (strcmp(opcode, "bgt") == 0) {
            codigo_numerico = 8;
            sscanf(linha, "%s %d %s", opcode, &op1, oplabel);
            op2 = busca_label(oplabel, tam_codigo);
        }
        else if (strcmp(opcode, "blt") == 0) {
            codigo_numerico = 9;
            sscanf(linha, "%s %d %s", opcode, &op1, oplabel);
            op2 = busca_label(oplabel, tam_codigo);
        }
        else if (strcmp(opcode, "out") == 0) {
            codigo_numerico = 10;
            sscanf(linha, "%s %d", opcode, &op1);
        }
        else if (strcmp(opcode, "in") == 0) {
            codigo_numerico = 11;
            sscanf(linha, "%s %d", opcode, &op1);
        }
        else if (strcmp(opcode, "stp") == 0) {
            codigo_numerico = 12;
        }
        else {
            printf("ERRO ETAPA 2: Comando '%s' nao traduzido!\n", opcode);
            exit(1);
        }
        
        codigo_gerado[tam_codigo].opcode = codigo_numerico;
        codigo_gerado[tam_codigo].op1 = op1;
        codigo_gerado[tam_codigo].op2 = op2;
        codigo_gerado[tam_codigo].op3 = op3;
        tam_codigo++;
    }

    fprintf(saida, "DEFINICOES %d\n", tam_simbolos);
    for (int i = 0; i < tam_simbolos; i++) {
        fprintf(saida, "%s %d\n", tab_simbolos[i].label, tab_simbolos[i].endereco);
    }

    fprintf(saida, "USO %d\n", tam_uso);
    for (int i = 0; i < tam_uso; i++) {
        fprintf(saida, "%d %s\n", tab_uso[i].endereco, tab_uso[i].label);
    }

    fprintf(saida, "CODIGO %d\n", tam_codigo);
    for (int i = 0; i < tam_codigo; i++) {
        fprintf(saida, "%d %d %d %d\n",
                codigo_gerado[i].opcode,
                codigo_gerado[i].op1,
                codigo_gerado[i].op2,
                codigo_gerado[i].op3);
    }

    fclose(entrada);
    fclose(saida);
}

// -- funcao principal chamada pelo main.c

void montar(char arquivo_entrada[], char arquivo_saida[]) {
    tam_simbolos = 0;
    tam_uso = 0;
    tam_codigo = 0;

    le_codigo(arquivo_entrada);
    gera_objeto(arquivo_entrada, arquivo_saida);
}
