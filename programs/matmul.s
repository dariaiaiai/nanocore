# matmul.s -- 2x2 integer matrix multiply C = A * B.
# A = [[1,2],[3,4]] at 0x1000, B = [[5,6],[7,8]] at 0x1010.
# Result C = [[19,22],[43,50]] stored at 0x1020.
# Demonstrates jal/ret function calls (a shift-add multiply routine), loops and
# loads/stores. Base RV32I has no hardware multiply, so mul is implemented here.

    li   s0, 0x1000      # A base
    li   s1, 0x1010      # B base
    li   s2, 0x1020      # C base

    # --- initialise A = [1,2,3,4] ---
    li   t0, 1
    sw   t0, 0(s0)
    li   t0, 2
    sw   t0, 4(s0)
    li   t0, 3
    sw   t0, 8(s0)
    li   t0, 4
    sw   t0, 12(s0)
    # --- initialise B = [5,6,7,8] ---
    li   t0, 5
    sw   t0, 0(s1)
    li   t0, 6
    sw   t0, 4(s1)
    li   t0, 7
    sw   t0, 8(s1)
    li   t0, 8
    sw   t0, 12(s1)

    li   s3, 0           # i
row:
    li   s4, 2
    bge  s3, s4, done    # for i in 0..1
    li   s5, 0           # j
col:
    li   s4, 2
    bge  s5, s4, row_next  # for j in 0..1
    li   s6, 0           # accumulator C[i][j]
    li   s7, 0           # k
kdot:
    li   s4, 2
    bge  s7, s4, store   # for k in 0..1

    # a1 = A[i][k] = A[i*2 + k]
    slli t0, s3, 1
    add  t0, t0, s7      # i*2 + k
    slli t0, t0, 2
    add  t0, t0, s0
    lw   a1, 0(t0)
    # a2 = B[k][j] = B[k*2 + j]
    slli t1, s7, 1
    add  t1, t1, s5      # k*2 + j
    slli t1, t1, 2
    add  t1, t1, s1
    lw   a2, 0(t1)

    jal  ra, mul         # a0 = a1 * a2
    add  s6, s6, a0      # accumulate
    addi s7, s7, 1
    j    kdot
store:
    # C[i*2 + j] = s6
    slli t0, s3, 1
    add  t0, t0, s5
    slli t0, t0, 2
    add  t0, t0, s2
    sw   s6, 0(t0)
    addi s5, s5, 1
    j    col
row_next:
    addi s3, s3, 1
    j    row
done:
    ecall

# --- mul: a0 = a1 * a2 via shift-add (leaf routine, uses ra) ---
mul:
    li   a0, 0
mul_loop:
    beqz a2, mul_done
    andi t6, a2, 1
    beqz t6, mul_shift
    add  a0, a0, a1
mul_shift:
    slli a1, a1, 1
    srli a2, a2, 1
    j    mul_loop
mul_done:
    ret
