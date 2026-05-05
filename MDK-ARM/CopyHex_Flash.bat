copy Audio_Card\Audio_Card.hex .\Audio_Card.hex

hex2bin Audio_Card.hex

for /f %%i in ('dir /b Audio_Card.bin') do (
set indexdx=%%~zi
)
ECHO %indexdx%

srec_cat.exe Audio_Card.bin -Binary -crop 0 %indexdx%  -STM32_Little_Endian %indexdx%  -o app.bin -Binary
