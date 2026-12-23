# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Ejecuta pluginval sobre el VST3 y espera a que termine de verdad.
# pluginval es una aplicación de ventana: lanzado con & sin redirección, PowerShell no lo espera, y con una tubería
# (| Select-String) la salida queda en el búfer y parece colgado. Aquí se lanza con Start-Process redirigiendo stdout y
# stderr a ficheros, se vigila que el log avance y se devuelve el código de salida de pluginval (0 = SUCCESS).
#
# Uso:  pwsh -File tools/run_pluginval.ps1 [-Plugin <ruta.vst3>] [-Strictness 10] [-StallMinutes 10] [-Log <fichero>]
# El ejecutable se toma de $env:PLUGINVAL o del PATH.
param(
    [string]$Plugin = "$PSScriptRoot/../build/KoniSynth_artefacts/Release/VST3/KoniSynth.vst3",
    [int]$Strictness = 10,
    [int]$StallMinutes = 10,
    [string]$Log = "$PSScriptRoot/../build/pluginval.log"
)
$ErrorActionPreference = 'Stop'

$exe = if ($env:PLUGINVAL) { $env:PLUGINVAL } else { (Get-Command pluginval -ErrorAction SilentlyContinue).Source }
if (-not $exe -or -not (Test-Path $exe)) { Write-Error "pluginval not found: set PLUGINVAL or add it to PATH"; exit 2 }
$Plugin = (Resolve-Path $Plugin).Path
$err = "$Log.err"

$p = Start-Process $exe -ArgumentList '--strictness-level', $Strictness, '--validate-in-process', "`"$Plugin`"" `
    -RedirectStandardOutput $Log -RedirectStandardError $err -NoNewWindow -PassThru

# Vigilancia (solo este proceso, por su id):
# - en Windows pluginval escribe SUCCESS o FAILED al final pero a veces el proceso no sale (medido 2026-12-10: más de
#   10 min abierto tras SUCCESS); se le dan 30 s y, si sigue abierto, se detiene y vale el resultado del log;
# - si el log no crece en StallMinutes antes del resultado, se da por colgado.
$last = -1; $still = 0; $limit = $StallMinutes * 12; $done = $null; $grace = 0
while (-not $p.HasExited) {
    Start-Sleep -Seconds 5
    $size = if (Test-Path $Log) { (Get-Item $Log).Length } else { 0 }
    if (-not $done) { $done = Select-String $Log -Pattern '^(SUCCESS|FAILED)' | Select-Object -Last 1 }
    if ($done) {
        if (++$grace -ge 6) { Stop-Process -Id $p.Id -Force; break }
        continue
    }
    if ($size -eq $last) { $still++ } else { $still = 0; $last = $size }
    if ($still -ge $limit) {
        Stop-Process -Id $p.Id -Force
        Write-Output "pluginval: no progress for $StallMinutes min, stopped. Last lines:"
        Get-Content $Log -Tail 5
        exit 3
    }
}

Get-Content $Log | Select-String -Pattern '^Starting tests in|!!!|FAILED|SUCCESS' | Select-Object -Last 4 | ForEach-Object { $_.Line }
$code = if ($p.HasExited -and -not $done) { $p.ExitCode }
        elseif ((Select-String $Log -Pattern '^SUCCESS' -Quiet) -and -not (Select-String $Log -Pattern '^FAILED|!!!' -Quiet)) { 0 }
        else { 1 }
Write-Output "pluginval result: $(if ($code -eq 0) { 'SUCCESS' } else { 'FAILED' })  (log: $((Resolve-Path $Log).Path))"
exit $code
