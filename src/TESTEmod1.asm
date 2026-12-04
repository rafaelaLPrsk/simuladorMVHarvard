// Le A (mem 0) e B (mem 1)
in 0
in 1
mv 0 0
mv 1 1

// Se A == B, salta para IGUAIS (no mod2)
beq 0 1 IGUAIS

// Calcula diferenca: r0 = A - B
sub 0 1

// Se r0 > 0 (A > B), salta para MAIOR (no mod2)
bgt 0 MAIOR

// Se r0 < 0 (A < B), salta para MENOR (interno no mod1)
blt 0 MENOR

MENOR:
st 0 2
out 2
br FIM
