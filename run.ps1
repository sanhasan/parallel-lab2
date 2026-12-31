[CmdletBinding()]
param(
    [ValidateSet('bfs', 'segtree', 'all')]
    [string]$Task = 'all',
    [switch]$TestsOnly,
    [switch]$BenchmarksOnly,
    [ValidateRange(1, 2147483647)]
    [int]$Threads = 4,
    [ValidateRange(1, 2147483647)]
    [int]$Runs = 5,
    [ValidateRange(0, [double]::MaxValue)]
    [double]$SpeedUp = 3,
    [ValidateRange(1, 1290)]
    [int]$BfsSize = 500,
    [ValidateRange(1, 536870912)]
    [int]$TreeSize = 10000000,
    [ValidateRange(1, 1000000000)]
    [int]$BatchSize = 500000,
    [string]$Compiler,
    [string]$ParlayDir = "$PSScriptRoot\parlaylib"
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
if ($TestsOnly -and $BenchmarksOnly) {
    throw 'Choose either -TestsOnly or -BenchmarksOnly.'
}

if (!$Compiler) {
    $Compiler = Get-Item 'C:\Program Files\JetBrains\CLion*\bin\mingw\bin\g++.exe' -ErrorAction SilentlyContinue |
        Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (!$Compiler) {
    $Compiler = (Get-Command g++.exe -CommandType Application -ErrorAction SilentlyContinue).Source
}
if (!$Compiler) { throw 'Specify the path to 64-bit g++.exe with -Compiler.' }
$Compiler = (Resolve-Path -LiteralPath $Compiler).Path
$include = (Resolve-Path -LiteralPath "$ParlayDir\include").Path
if (!(Test-Path -LiteralPath "$include\parlay\parallel.h")) {
    throw 'Specify the ParlayLib directory with -ParlayDir.'
}

$tasks = if ($Task -eq 'all') { 'bfs', 'segtree' } else { $Task }
$build = New-Item -ItemType Directory -Path "$PSScriptRoot\build\$(New-Guid)"
$utf8 = [Text.UTF8Encoding]::new($false)
$readme = "$PSScriptRoot\README.md"

function Build-Program($name, $source) {
    $exe = "$($build.FullName)\$name-$source.exe"
    $flags = @('-std=c++20', '-O3', '-Wall', '-Wextra', '-pthread', '-static',
               '-DPARLAY_ELASTIC_PARALLELISM=0', "-I$include")
    if ($source -eq 'bench') {
        $flags += '-DNDEBUG', '-march=native'
    } else {
        $flags += '-Wpedantic'
    }
    Push-Location -LiteralPath (Split-Path -Parent $Compiler)
    try {
        & $Compiler @flags "$PSScriptRoot\$name\$source.cpp" -o $exe
    } finally {
        Pop-Location
    }
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed for $name/$source.cpp" }
    return $exe
}

function Invoke-Benchmark($name) {
    $exe = Build-Program $name 'bench'
    $target = $SpeedUp.ToString([Globalization.CultureInfo]::InvariantCulture)
    if ($name -eq 'bfs') {
        $title = 'BFS'
        $parameters = @($BfsSize, $Runs, $Threads, $target)
    } else {
        $title = 'Дерево отрезков'
        $parameters = @($TreeSize, $BatchSize, $Runs, $Threads, $target)
    }

    $header = "### $title · $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss zzz')"
    Write-Host $header
    $report = [Text.StringBuilder]::new()
    [void]$report.Append("$header`n`n")
    $process = [Diagnostics.Process]::new()
    try {
        $process.StartInfo.FileName = $exe
        $process.StartInfo.Arguments = $parameters -join ' '
        $process.StartInfo.UseShellExecute = $false
        $process.StartInfo.RedirectStandardOutput = $true
        $process.StartInfo.StandardOutputEncoding = $utf8
        [void]$process.Start()
        while ($null -ne ($line = $process.StandardOutput.ReadLine())) {
            Write-Host $line
            [void]$report.Append("$line`n")
        }
        $process.WaitForExit()
        $result = $process.ExitCode
    } finally {
        $process.Dispose()
    }

    if ($result -eq 0 -or ($result -eq 1 -and $report.ToString().Contains('**Среднее'))) {
        $prefix = if ([IO.File]::Exists($readme) -and [IO.FileInfo]::new($readme).Length) { "`n`n" } else { '' }
        [IO.File]::AppendAllText($readme, $prefix + $report.ToString(), $utf8)
    }
    return $result
}

$status = 0
try {
    if (!$BenchmarksOnly) {
        foreach ($name in $tasks) {
            $exe = Build-Program $name 'tests'
            & $exe $Threads
            if ($LASTEXITCODE -ne 0) { throw "Tests failed for $name" }
        }
    }
    if (!$TestsOnly) {
        foreach ($name in $tasks) {
            if ((Invoke-Benchmark $name) -ne 0) { $status = 1 }
        }
    }
} finally {
    Remove-Item -LiteralPath $build.FullName -Recurse -Force
}
exit $status
