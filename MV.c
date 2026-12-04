// MAQUINA VIRTUAL (Arquitetura Harvard):
// Carrega o executavel (programa_ps.txt) na memoria de codigo (256 palavras)
// e executa o ciclo Busca -> Decode -> Execute usando 4 registradores,
// PC e memoria de dados (64 palavras) ate encontrar a instrucao de parada (stp).

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int opcode;
    int op1;
    int op2;
    int op3;
} instrucao;

typedef struct {
    instrucao memoria_codigo[256];
    int memoria_dados[64];
    int tam_codigo;
    int pc;
    int reg[4];
} MV;

static MV minha_mv; //declara que a maquina so esta dentro desse arquivo

void carregaPrograma(char nome_arquivo[]) {
    int fpc = 0;
    int total = 0;
    int fopcode, fop1, fop2, fop3;
    char linha[100];

    FILE *arquivo = fopen(nome_arquivo, "r");
    if (arquivo == NULL) {
        printf("Erro: Nao foi possivel abrir o arquivo '%s'.\n", nome_arquivo);
        exit(1);
    }

    while (fgets(linha, sizeof(linha), arquivo) != NULL && fpc < 256) {
        fopcode = 0; fop1 = 0; fop2 = 0; fop3 = 0;
        total = sscanf(linha, "%d %d %d %d", &fopcode, &fop1, &fop2, &fop3);

        if (total > 0) {
            minha_mv.memoria_codigo[fpc].opcode = fopcode;
            minha_mv.memoria_codigo[fpc].op1 = fop1;
            minha_mv.memoria_codigo[fpc].op2 = fop2;
            minha_mv.memoria_codigo[fpc].op3 = fop3;
            fpc++;
        }
    }

    minha_mv.tam_codigo = fpc;
    fclose(arquivo);

    printf("\nPrograma carregado - %d instrucoes lidas\n\n", fpc);
}

void processador() {
    minha_mv.pc = 0;
    int rodando = 1;

    printf(" --- \n");

    while (rodando && minha_mv.pc >= 0 && minha_mv.pc < minha_mv.tam_codigo) {
        instrucao inst = minha_mv.memoria_codigo[minha_mv.pc];
        minha_mv.pc++;

        switch (inst.opcode) {
            case 0:
                minha_mv.reg[inst.op1] = minha_mv.reg[inst.op1] + minha_mv.reg[inst.op2];
                break;

            case 1:
                minha_mv.reg[inst.op1] = minha_mv.reg[inst.op1] - minha_mv.reg[inst.op2];
                break;

            case 2:
                minha_mv.reg[inst.op1] = minha_mv.reg[inst.op1] * minha_mv.reg[inst.op2];
                break;

            case 3:
                if (minha_mv.reg[inst.op2] != 0) {
                    minha_mv.reg[inst.op1] = minha_mv.reg[inst.op1] / minha_mv.reg[inst.op2];
                } else {
                    printf("Erro: Divisao por zero no PC %d\n", minha_mv.pc - 1);
                    rodando = 0;
                }
                break;

            case 4:
                minha_mv.reg[inst.op1] = minha_mv.memoria_dados[inst.op2];
                break;

            case 5:
                minha_mv.memoria_dados[inst.op2] = minha_mv.reg[inst.op1];
                break;

            case 6:
                minha_mv.pc = inst.op1;
                break;

            case 7:
                if (minha_mv.reg[inst.op1] == minha_mv.reg[inst.op2]) {
                    minha_mv.pc = inst.op3;
                }
                break;

            case 8:
                if (minha_mv.reg[inst.op1] > 0) {
                    minha_mv.pc = inst.op2;
                }
                break;

            case 9:
                if (minha_mv.reg[inst.op1] < 0) {
                    minha_mv.pc = inst.op2;
                }
                break;

            case 10:
                printf("Saida: %d\n", minha_mv.memoria_dados[inst.op1]);
                break;

            case 11:
                printf("Digite um valor de entrada: ");
                scanf("%d", &minha_mv.memoria_dados[inst.op1]);
                break;

            case 12:
                printf("Fim da execucao (stp).\n");
                rodando = 0;
                break;

            default:
                printf("Instrucao invalida (%d) no endereco %d\n", inst.opcode, minha_mv.pc - 1);
                rodando = 0;
                break;
        }
    }
}

void executar_mv(char nome_arquivo[]) {
    minha_mv.tam_codigo = 0;
    for (int i = 0; i < 4; i++) minha_mv.reg[i] = 0;
    for (int i = 0; i < 64; i++) minha_mv.memoria_dados[i] = 0;

    carregaPrograma(nome_arquivo);
    processador();
}
