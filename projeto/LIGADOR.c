// LIGADOR (Linker):
// Recebe dois arquivos objeto (.obj), calcula os deslocamentos (offsets),
// monta a tabela global de simbolos, reloca saltos internos, resolve
// referencias externas (-1) e gera o executavel final (programa_ps.txt).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


typedef struct {
    char label[20];
    int endereco;
} simbolo_lig;

typedef struct {
    int opcode;
    int op1;
    int op2;
    int op3;
} instrucao_lig;

// Representa um arquivo (.obj) 
typedef struct {
    simbolo_lig definicoes[100]; // Rótulos definidos dentro do módulo
    int tam_def;
    simbolo_lig usos[100];       // Rótulos externos pendentes
    int tam_uso;
    instrucao_lig codigo[256];   // Instruções já montadas no módulo
    int tam_cod;
} modulo_obj;

// Guarda os dois módulos .obj que serão unidos em um único executável (programa_ps.txt)
static modulo_obj modulos[2]; //testado com 2

// Tabela Global de Símbolos: para reunir as definições dos dois módulos já com endereços corrigidos
static simbolo_lig tab_global[200];
static int tam_global = 0;



//ETAPA 1: Carrega DEFINICOES, USO e CODIGO 
static void ler_objeto(char nome_arquivo[], int idx) {

    FILE *arq = fopen(nome_arquivo, "r");
    if (arq == NULL) {

        exit(1); // cancela a execução do programa se não conseguir abrir o arquivo .obj
    }

    char secao[20];

    fscanf(arq, "%s %d", secao, &modulos[idx].tam_def); // Lê o tamanho da seção de definições

    //tendo lido o tamanho da seção, lê cada definição de label e endereço
    for (int i = 0; i < modulos[idx].tam_def; i++) { 
        fscanf(arq, "%s %d",
               modulos[idx].definicoes[i].label,
               &modulos[idx].definicoes[i].endereco);
    }

// Lê a seção USO (linha onde o label externo)
    fscanf(arq, "%s %d", secao, &modulos[idx].tam_uso);
    for (int i = 0; i < modulos[idx].tam_uso; i++) {
        fscanf(arq, "%d %s",
               &modulos[idx].usos[i].endereco,
               modulos[idx].usos[i].label);
    }

// Lê a seção CODIGO (todas as instruções numéricas do módulo)
    fscanf(arq, "%s %d", secao, &modulos[idx].tam_cod);
    for (int i = 0; i < modulos[idx].tam_cod; i++) {
        fscanf(arq, "%d %d %d %d",
               &modulos[idx].codigo[i].opcode,
               &modulos[idx].codigo[i].op1,
               &modulos[idx].codigo[i].op2,
               &modulos[idx].codigo[i].op3);
    }

    fclose(arq);
}


//-------- 


// Busca um label na tabela global e retorna seu endereço absoluto, ou -1 se não encontrado
static int buscar_global(char nome[]) {
    for (int i = 0; i < tam_global; i++) {
        if (strcmp(tab_global[i].label, nome) == 0) {
            return tab_global[i].endereco;
        }
    }
    return -1;
}

// ETAPA 2: MONTAGEM DA TABELA GLOBAL DE SÍMBOLOS
static void montar_tabela_global(int offsets[]) {
    tam_global = 0;

    for (int m = 0; m < 2; m++) { //percorre cada modulo

        for (int i = 0; i < modulos[m].tam_def; i++) {

            //CASO ERRO
            if (buscar_global(modulos[m].definicoes[i].label) != -1) { //quando o label já existe na tabela global
                printf("Erro de ligacao: simbolo '%s' definido mais de uma vez.\n", modulos[m].definicoes[i].label);
                exit(1); //para a execução
            }

            //adiciona o label na tabela global com o endereço corrigido pelo offset do módulo
            strcpy(tab_global[tam_global].label, modulos[m].definicoes[i].label);
            // O endereço absoluto do label é o endereço relativo do módulo + o offset do módulo
            tab_global[tam_global].endereco = modulos[m].definicoes[i].endereco + offsets[m];

            tam_global++;
        }
    }
}


//ETAPA 3: RELOCAÇÃO DE ENDEREÇOS RELATIVOS (TABELA DE DEFINIÇÃO)

static void relocar_modulo(int idx, int offset) {
    if (offset == 0) { //pula modulo 0
        return;
    }

    //se o deslocamento
    for (int i = 0; i < modulos[idx].tam_cod; i++) { //passa por tds os códigos do módulo 1 (idx=1) e corrige os endereços relativos
        int op = modulos[idx].codigo[i].opcode;
        
        //Apenas as instruções de salto (6, 7, 8 e 9)

        if (op == 6 && modulos[idx].codigo[i].op1 >= 0) { // 
            modulos[idx].codigo[i].op1 += offset;
        }
        else if (op == 7 && modulos[idx].codigo[i].op3 >= 0) {
            modulos[idx].codigo[i].op3 += offset;
        }
        else if ((op == 8 || op == 9) && modulos[idx].codigo[i].op2 >= 0) {
            modulos[idx].codigo[i].op2 += offset;
        }
    }
}

//ETAPA 4: RESOLUÇÃO DE SÍMBOLOS EXTERNOS (TABELA DE USO) 

static void resolver_usos(int idx) {

    for (int i = 0; i < modulos[idx].tam_uso; i++) {
        int linha = modulos[idx].usos[i].endereco;
        int destino = buscar_global(modulos[idx].usos[i].label);

        if (destino == -1) {
            printf("Erro de ligacao: simbolo '%s' nao encontrado.\n",
                   modulos[idx].usos[i].label);
            exit(1);
        }

        int op = modulos[idx].codigo[linha].opcode;

        if (op == 6) {
            modulos[idx].codigo[linha].op1 = destino;
        }
        else if (op == 7) {
            modulos[idx].codigo[linha].op3 = destino;
        }
        else if (op == 8 || op == 9) {
            modulos[idx].codigo[linha].op2 = destino;
        }
    }
}

static void gravar_executavel(char arquivo_saida[]) {
    FILE *saida = fopen(arquivo_saida, "w");
    if (saida == NULL) {
        printf("Erro: Nao foi possivel criar '%s'.\n", arquivo_saida);
        exit(1);
    }

//ETAPA 5: GRAVAÇÃO DO EXECUTÁVEL FINAL (programa_ps.txt) 
//Concatena o código do módulo 0 seguido pelo código do módulo 1
    for (int m = 0; m < 2; m++) {
        for (int i = 0; i < modulos[m].tam_cod; i++) {
            fprintf(saida, "%d %d %d %d\n",
                    modulos[m].codigo[i].opcode,
                    modulos[m].codigo[i].op1,
                    modulos[m].codigo[i].op2,
                    modulos[m].codigo[i].op3);
        }
    }

    fclose(saida);
}


//PONTO DE ENTRADA DO LIGADOR (CHAMADO PELO main.c)


void ligar(char obj1[], char obj2[], char arquivo_saida[]) {
    
    //1: LEITURA DOS ARQUIVOS .OBJ
    ler_objeto(obj1, 0);
    ler_objeto(obj2, 1);

    // Verifica se o tamanho total do código não excede 256 instruções
    if (modulos[0].tam_cod + modulos[1].tam_cod > 256) {
        printf("Erro! programa final excede 256 instrucoes.\n");
        exit(1);
    }

    //2: MONTAGEM DA TABELA GLOBAL DE SÍMBOLOS
    //qual linha da memória cada módulo vai começar a ocupar (offset)
    int offsets[2];
    offsets[0] = 0;
    offsets[1] = modulos[0].tam_cod;


    montar_tabela_global(offsets);
    relocar_modulo(1, offsets[1]);
    resolver_usos(0);
    resolver_usos(1);
    gravar_executavel(arquivo_saida);
}
