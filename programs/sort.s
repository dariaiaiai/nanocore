# sort.s -- in-place bubble sort of a 6-element array in memory.
# Builds the array at 0x1000, sorts ascending, leaves the result in memory.
# Exercises loads/stores (cache) and load-use pipeline hazards.

    li   s0, 0x1000      # array base
    li   t0, 5
    sw   t0, 0(s0)
    li   t0, 2
    sw   t0, 4(s0)
    li   t0, 8
    sw   t0, 8(s0)
    li   t0, 1
    sw   t0, 12(s0)
    li   t0, 9
    sw   t0, 16(s0)
    li   t0, 3
    sw   t0, 20(s0)

    li   s1, 6           # n
    addi s2, s1, -1      # pass limit = n-1
outer:
    blez s2, sorted
    li   t0, 0           # j = 0
inner:
    bge  t0, s2, next    # while j < limit
    slli t2, t0, 2
    add  t3, s0, t2      # &a[j]
    lw   t4, 0(t3)       # a[j]
    lw   t5, 4(t3)       # a[j+1]   (load-use hazard into ble below)
    ble  t4, t5, noswap
    sw   t5, 0(t3)       # swap
    sw   t4, 4(t3)
noswap:
    addi t0, t0, 1
    j    inner
next:
    addi s2, s2, -1
    j    outer
sorted:
    ecall
