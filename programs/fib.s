# fib.s -- iterative Fibonacci.
# Computes fib(10) = 55, leaves it in a0, and stores it to memory at 0x1000.

    li   a7, 10          # n
    li   t0, 0           # f(0)
    li   t1, 1           # f(1)
    li   t2, 0           # i
loop:
    bge  t2, a7, done    # while i < n
    add  t3, t0, t1      # next = f0 + f1
    mv   t0, t1
    mv   t1, t3
    addi t2, t2, 1
    j    loop
done:
    mv   a0, t0          # result = f(n)
    li   t4, 0x1000
    sw   a0, 0(t4)       # store result to memory
    ecall
