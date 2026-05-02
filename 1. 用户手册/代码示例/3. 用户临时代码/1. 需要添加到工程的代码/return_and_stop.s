;此处汇编实现返回临时代码执行结果

                AREA    RET, NOINIT, READWRITE, ALIGN=3
__ret           SPACE   12

                AREA    |.text|, CODE, READONLY

Return_and_Stop PROC
                EXPORT  Return_and_Stop [WEAK]

                LDR     R2, =__ret
                LDR     R3, =0x1E2D3C4B
                NOP
                STR     R3, [R2], #4
                STR     R0, [R2], #4
                STR     R1, [R2]
                LDR     R0, =__ret
                BKPT    0xAB
                ENDP
                
                END
