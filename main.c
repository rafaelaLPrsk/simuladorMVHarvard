// MAIN (Orquestrador do sistema):
// Integra tudo: chama o Montador para cada modulo .asm, passa os .obj gerados para o Ligador e envia o executavel final para a MV.

#include "MONTADOR.h"
#include "LIGADOR.h"
#include "MV.h"

int main() {
    montar("TESTEmod1.asm", "mod1.obj"); 
    montar("TESTEmod2.asm", "mod2.obj");
    ligar("mod1.obj", "mod2.obj", "programa_ps.txt");
    executar_mv("programa_ps.txt");
    return 0;
}