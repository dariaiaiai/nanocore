// Combinational RV32I ALU in Verilog -- digital-logic / Electrical Engineering.
// Operation select matches src/cpu/alu.hpp (AluOp enum order).
module alu #(
    parameter WIDTH = 32
) (
    input  wire [WIDTH-1:0] a,
    input  wire [WIDTH-1:0] b,
    input  wire [3:0]       op,
    output reg  [WIDTH-1:0] y,
    output wire             zero
);
    wire [4:0] shamt = b[4:0];

    always @(*) begin
        case (op)
            4'd0: y = a + b;                                   // ADD
            4'd1: y = a - b;                                   // SUB
            4'd2: y = a & b;                                   // AND
            4'd3: y = a | b;                                   // OR
            4'd4: y = a ^ b;                                   // XOR
            4'd5: y = a << shamt;                              // SLL
            4'd6: y = a >> shamt;                              // SRL
            4'd7: y = $signed(a) >>> shamt;                   // SRA
            4'd8: y = ($signed(a) < $signed(b)) ? 32'd1 : 32'd0; // SLT
            4'd9: y = (a < b) ? 32'd1 : 32'd0;                // SLTU
            default: y = {WIDTH{1'b0}};
        endcase
    end

    assign zero = (y == {WIDTH{1'b0}});
endmodule
