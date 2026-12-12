#requires -Version 5.1
param([switch] $BuildAll)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot

function Find-Executable([string] $Name) {
    $application = Get-Command $Name -CommandType Application -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if ($application) { $application.Source }
}

function Find-Toolchain {
    $ninja = Find-Executable 'ninja.exe'
    $gcc = Find-Executable 'gcc.exe'
    $gxx = Find-Executable 'g++.exe'
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'

    if (-not $ninja -and (Test-Path -LiteralPath $vswhere -PathType Leaf)) {
        $ninja = & $vswhere -latest -products '*' -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe' |
            Select-Object -First 1
    }

    if ($ninja -and $gcc -and $gxx) {
        return @('-G', 'Ninja', "-DCMAKE_MAKE_PROGRAM:FILEPATH=$ninja",
            "-DCMAKE_C_COMPILER:FILEPATH=$gcc", "-DCMAKE_CXX_COMPILER:FILEPATH=$gxx")
    }

    if (Test-Path -LiteralPath $vswhere -PathType Leaf) {
        $vsArgs = @('-latest', '-products', '*', '-version', '[17.0,18.0)',
            '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath')
        if (& $vswhere @vsArgs) { return @('-G', 'Visual Studio 17 2022', '-A', 'x64') }
    }

    throw 'Нужны Ninja и GCC (MinGW-w64) либо Visual Studio 2022 с компонентами C++.'
}

function Invoke-CMake([string] $Executable, [string[]] $Arguments, [string] $Stage) {
    # Windows PowerShell wraps native stderr in ErrorRecord objects.
    $ErrorActionPreference = 'Continue'
    & $Executable @Arguments 2>&1 | ForEach-Object {
        if ($_ -is [System.Management.Automation.ErrorRecord]) {
            $_.Exception.Message
        }
        else { [string] $_ }
    }
    if ($LASTEXITCODE -ne 0) { throw "CMake: $Stage (код $LASTEXITCODE)." }
}

function Invoke-AllConfigurations {
    [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)
    if (-not (Test-Path -LiteralPath (Join-Path $projectRoot 'CMakeLists.txt') -PathType Leaf)) {
        throw "Файл CMakeLists.txt отсутствует в $projectRoot."
    }
    $cmake = Find-Executable 'cmake.exe'
    $jobs = [Math]::Min(8, [Environment]::ProcessorCount)
    $failed = $false

    foreach ($configuration in @('Debug', 'Release')) {
        Write-Output "::TVISION|$configuration|Configure"
        $buildDirectory = Join-Path $projectRoot "BUILD\$configuration"
        try {
            if (-not $cmake) { throw 'cmake.exe отсутствует в PATH.' }

            Write-Output "$configuration — $buildDirectory"
            $configureArgs = @('-S', $projectRoot, '-B', $buildDirectory,
                "-DCMAKE_BUILD_TYPE:STRING=$configuration", '-DTV_BUILD_EXAMPLES:BOOL=ON',
                '-DTV_BUILD_TESTS:BOOL=OFF', '-DTV_SPLIT_BUILD_OUTPUTS:BOOL=ON')
            $cache = Join-Path $buildDirectory 'CMakeCache.txt'
            if (Test-Path -LiteralPath $cache -PathType Leaf) {
                if (Select-String -LiteralPath $cache -Pattern '^CMAKE_CONFIGURATION_TYPES:' -Quiet) {
                    $configureArgs += "-DCMAKE_CONFIGURATION_TYPES:STRING=$configuration"
                }
            }
            else {
                $toolchain = @(Find-Toolchain)
                $configureArgs += $toolchain
                if ($toolchain[1] -eq 'Visual Studio 17 2022') {
                    $configureArgs += "-DCMAKE_CONFIGURATION_TYPES:STRING=$configuration"
                }
            }

            Invoke-CMake $cmake $configureArgs 'ошибка конфигурации'

            Write-Output "::TVISION|$configuration|Build"
            Invoke-CMake $cmake @('--build', $buildDirectory, '--config', $configuration,
                '--parallel', $jobs) 'ошибка сборки'

            Write-Output "::TVISION|$configuration|Success"
        }
        catch {
            Write-Output $_.Exception.Message
            Write-Output "::TVISION|$configuration|Failure"
            $failed = $true
        }
    }
    if ($failed) { exit 1 }
    exit 0
}

if ($BuildAll) {
    $buildRoot = Join-Path $projectRoot 'BUILD'
    [void] [System.IO.Directory]::CreateDirectory($buildRoot)
    try {
        $buildLock = [System.IO.File]::Open((Join-Path $buildRoot '.builder.lock'),
            'OpenOrCreate', 'ReadWrite', 'None')
    }
    catch [System.IO.IOException] {
        throw "Не удалось заблокировать каталог сборки $buildRoot. $($_.Exception.Message)"
    }
    try { Invoke-AllConfigurations }
    finally { $buildLock.Dispose() }
}

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()

$form = New-Object System.Windows.Forms.Form
$form.Text = 'Сборка Turbo Vision'
$form.StartPosition = 'CenterScreen'
$form.ClientSize = New-Object System.Drawing.Size(850, 530)
$form.MinimumSize = New-Object System.Drawing.Size(580, 360)
$form.Font = New-Object System.Drawing.Font('Segoe UI', 10)
$form.Padding = New-Object System.Windows.Forms.Padding(12)

$layout = New-Object System.Windows.Forms.TableLayoutPanel
$layout.Dock = 'Fill'
$layout.ColumnCount = 1
$layout.RowCount = 3
[void] $layout.RowStyles.Add((New-Object System.Windows.Forms.RowStyle('AutoSize')))
[void] $layout.RowStyles.Add((New-Object System.Windows.Forms.RowStyle('AutoSize')))
[void] $layout.RowStyles.Add((New-Object System.Windows.Forms.RowStyle('Percent', 100)))
$form.Controls.Add($layout)

$toolbar = New-Object System.Windows.Forms.FlowLayoutPanel
$toolbar.AutoSize = $true
$toolbar.Dock = 'Fill'
$toolbar.WrapContents = $false
$layout.Controls.Add($toolbar, 0, 0)

$buildButton = New-Object System.Windows.Forms.Button
$buildButton.Text = 'Собрать всё'
$buildButton.AutoSize = $true
$toolbar.Controls.Add($buildButton)
$form.AcceptButton = $buildButton

$stage = New-Object System.Windows.Forms.Label
$stage.Text = 'Готово к сборке'
$stage.AutoSize = $true
$stage.Margin = New-Object System.Windows.Forms.Padding(12, 8, 0, 0)
$toolbar.Controls.Add($stage)

$results = New-Object System.Windows.Forms.FlowLayoutPanel
$results.AutoSize = $true
$results.Dock = 'Fill'
$results.WrapContents = $false
$layout.Controls.Add($results, 0, 1)

$statusLabels = @{}
$resultState = @{}
foreach ($configuration in @('Debug', 'Release')) {
    $label = New-Object System.Windows.Forms.Label
    $label.AutoSize = $true
    $label.Margin = New-Object System.Windows.Forms.Padding(3, 5, 24, 8)
    $label.Text = "$configuration — ожидание"
    $statusLabels[$configuration] = $label
    $results.Controls.Add($label)
}

$log = New-Object System.Windows.Forms.TextBox
$log.Multiline = $true
$log.ReadOnly = $true
$log.Dock = 'Fill'
$log.ScrollBars = 'Both'
$log.WordWrap = $false
$log.Font = New-Object System.Drawing.Font('Consolas', 10)
$layout.Controls.Add($log, 0, 2)

$worker = @{ Process = $null; Streams = @() }
$progressText = @{
    Configure = 'настройка CMake'
    Build = 'сборка'
    Success = 'успешно'
    Failure = 'ошибка'
}

$timer = New-Object System.Windows.Forms.Timer
$timer.Interval = 100
$timer.Add_Tick({
    $lines = New-Object System.Collections.Generic.List[string]
    foreach ($stream in $worker.Streams) {
        for ($count = 0; $count -lt 250 -and $stream.Next -and $stream.Next.IsCompleted; ++$count) {
            $line = $stream.Next.GetAwaiter().GetResult()
            $stream.Next = if ($null -ne $line) { $stream.Reader.ReadLineAsync() }
            if ($null -eq $line) { break }
            if ($line -match '^::TVISION\|(Debug|Release)\|(Configure|Build|Success|Failure)$') {
                $configuration, $status = $Matches[1], $Matches[2]
                $resultState[$configuration] = $status
                $statusLabels[$configuration].Text = "$configuration — $($progressText[$status])"
                $stage.Text = $statusLabels[$configuration].Text
                if ($status -eq 'Success') { $statusLabels[$configuration].ForeColor = 'DarkGreen' }
                if ($status -eq 'Failure') { $statusLabels[$configuration].ForeColor = 'Firebrick' }
            }
            else { $lines.Add($line) }
        }
    }
    if ($lines.Count) {
        $log.AppendText(($lines -join [Environment]::NewLine) + [Environment]::NewLine)
    }
    $streamPending = $worker.Streams | Where-Object { $null -ne $_.Next }
    if ($worker.Process.HasExited -and -not $streamPending) {
        $timer.Stop()
        foreach ($configuration in @('Debug', 'Release')) {
            if ($resultState[$configuration] -notin @('Success', 'Failure')) {
                $statusLabels[$configuration].Text = "$configuration — прервано"
                $statusLabels[$configuration].ForeColor = 'Firebrick'
            }
        }
        $stage.Text = if ($worker.Process.ExitCode -eq 0) { 'Сборка завершена' } else { 'Сборка завершена с ошибками' }
        $worker.Process.Dispose()
        $worker.Process = $null
        $worker.Streams = @()
        $buildButton.Enabled = $true
    }
})

$scriptFile = $PSCommandPath
$buildButton.Add_Click({
    $log.Clear()
    $stage.Text = 'Запуск сборки'
    $buildButton.Enabled = $false
    $resultState.Clear()
    foreach ($configuration in @('Debug', 'Release')) {
        $statusLabels[$configuration].Text = "$configuration — ожидание"
        $statusLabels[$configuration].ForeColor = [System.Drawing.SystemColors]::ControlText
    }

    $process = New-Object System.Diagnostics.Process
    try {
        $start = $process.StartInfo
        $start.FileName = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
        $start.Arguments = '-NoProfile -NonInteractive -ExecutionPolicy Bypass -File "' + $scriptFile + '" -BuildAll'
        $start.WorkingDirectory = $projectRoot
        $start.UseShellExecute = $false
        $start.CreateNoWindow = $true
        $start.RedirectStandardOutput = $true
        $start.RedirectStandardError = $true
        $start.StandardOutputEncoding = [System.Text.Encoding]::UTF8
        $start.StandardErrorEncoding = [System.Text.Encoding]::UTF8
        [void] $process.Start()
        foreach ($reader in @($process.StandardOutput, $process.StandardError)) {
            $worker.Streams += @{ Reader = $reader; Next = $reader.ReadLineAsync() }
        }
        $worker.Process = $process
        $timer.Start()
    }
    catch {
        $process.Dispose()
        $worker.Streams = @()
        $stage.Text = 'Ошибка запуска'
        $log.AppendText($_.Exception.Message + [Environment]::NewLine)
        $buildButton.Enabled = $true
    }
})

$form.Add_FormClosing({
    param($sender, $eventArgs)
    if ($worker.Process) {
        $eventArgs.Cancel = $true
        $stage.Text = 'Дождитесь завершения сборки'
    }
})

[void] $form.ShowDialog()
$timer.Dispose()
$form.Dispose()
