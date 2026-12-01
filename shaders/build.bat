@echo off
rem Compile every .fx in the given directory (default: this one) as an fx_2_0 effect with the
rem October 2006 SDK fxc (D3DX9 9.15.779), preshaders disabled (/Op), matching the shipped blobs.
set SRC=%~1
if "%SRC%"=="" set SRC=%~dp0
cd /d "%SRC%"
set FXC="C:\Program Files (x86)\Microsoft DirectX SDK (October 2006)\Utilities\Bin\x86\fxc.exe"
for %%f in (*.fx) do (
  %FXC% /nologo /T fx_2_0 /Op /Fo "%%~nf.fxo" "%%f" >nul || echo FAIL %%f
)
