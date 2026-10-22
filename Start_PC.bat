@echo off
cd /d "%~dp0"
start "" "%~dp0KUB_KiberUniversitetBudushego.exe" -dx12 -dpcvars=r.PSOPrecaching=0,r.ShaderPipelineCache.Enabled=0 -nohmd -windowed -ResX=1600 -ResY=900
