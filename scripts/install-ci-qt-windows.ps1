param(
    [Parameter(Mandatory)]
    [ValidatePattern('^6\.\d+\.\d+$')]
    [string]$Version
)

$ErrorActionPreference = 'Stop'
$versionKey = $Version.Replace('.', '')
$repository = "https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_$versionKey/qt6_${versionKey}_msvc2022_64"
$downloadDir = Join-Path $env:RUNNER_TEMP "qt-$Version-archives"
$qtRoot = Join-Path $env:RUNNER_TEMP "qt-$Version-msvc2022_64"
$null = New-Item -ItemType Directory -Force -Path $downloadDir, $qtRoot

function Get-QtFile([string]$Url, [string]$Destination) {
    & curl.exe --fail --silent --show-error --location --retry 3 --max-time 300 --output $Destination $Url
    if ($LASTEXITCODE -ne 0) {
        throw "Qt download failed for $Url"
    }
}

$indexPath = Join-Path $downloadDir 'Updates.xml'
Get-QtFile "$repository/Updates.xml" $indexPath
[xml]$index = Get-Content $indexPath -Raw
$packagePrefixes = @(
    "qt.qt6.$versionKey.win64_msvc2022_64",
    "qt.qt6.$versionKey.addons.qtmultimedia.win64_msvc2022_64"
)
$archiveModules = 'qtbase', 'qtsvg', 'qtdeclarative', 'qttools', 'qttranslations', 'qtmultimedia', 'opengl32sw'
$foundModules = @()
foreach ($name in $packagePrefixes) {
    $package = $index.Updates.PackageUpdate | Where-Object Name -eq $name | Select-Object -First 1
    if (!$package -or $package.Version -notmatch "^$([regex]::Escape($Version))-") {
        throw "Missing Qt $Version SDK metadata for $name"
    }
    foreach ($archive in ($package.DownloadableArchives -split ',\s*')) {
        $module = ($archive -split '-', 2)[0]
        if ($module -notin $archiveModules) {
            continue
        }
        if ($archive -notmatch '^[A-Za-z0-9_.-]+\.7z$') {
            throw "Invalid Qt archive filename: $archive"
        }
        $url = "$repository/$name/$($package.Version)$archive"
        $archivePath = Join-Path $downloadDir $archive
        Get-QtFile "$url.sha256" "$archivePath.sha256"
        $expectedHash = ((Get-Content "$archivePath.sha256" -Raw).Trim() -split '\s+', 2)[0]
        Get-QtFile $url $archivePath
        if ($expectedHash -notmatch '^[a-fA-F0-9]{64}$' -or
            (Get-FileHash -Algorithm SHA256 $archivePath).Hash -ne $expectedHash) {
            throw "Qt archive checksum mismatch: $archive"
        }
        $destination = $qtRoot
        if ($module -eq 'opengl32sw') {
            $destination = Join-Path $qtRoot 'bin'
        }
        & 7z x $archivePath "-o$destination" -y -bso0 -bsp0
        if ($LASTEXITCODE -ne 0) {
            throw "Could not extract $archive"
        }
        Remove-Item $archivePath
        $foundModules += $module
    }
}
foreach ($required in 'qtbase', 'qtsvg', 'qtdeclarative', 'qtmultimedia') {
    if ($required -notin $foundModules) { throw "Missing Qt SDK archive for $required" }
}

$qtBin = Join-Path $qtRoot 'bin'
Set-Content (Join-Path $qtBin 'qt.conf') "[Paths]`nPrefix=.."
$installedVersion = & (Join-Path $qtBin 'qmake.exe') -query QT_VERSION
if ($LASTEXITCODE -ne 0 -or $installedVersion -ne $Version) {
    throw "Expected Qt $Version, found $installedVersion"
}
Add-Content $env:GITHUB_ENV "QT_ROOT_DIR=$qtRoot"
Add-Content $env:GITHUB_ENV "QT_PLUGIN_PATH=$(Join-Path $qtRoot 'plugins')"
Add-Content $env:GITHUB_PATH $qtBin
