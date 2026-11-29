lda #<{c1}
clc
adc {z2}
sta {m1}
lda #>{c1}
adc #0
sta {m1}+1
