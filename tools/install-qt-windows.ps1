$ErrorActionPreference = 'Stop'
$repo = 'https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_6121/qt6_6121_msvc2022_64'
[xml]$metadata = (Invoke-WebRequest "$repo/Updates.xml").Content
$sdk = "$env:RUNNER_TEMP/Qt"
$modules = 'qtbase','qttools','qtsvg','qttranslations','qtserialport','qtwebsockets','qtmultimedia','qt5compat','qtdeclarative'
foreach ($package in $metadata.Updates.PackageUpdate) {
  foreach ($archive in ($package.DownloadableArchives -split ', ')) {
    if (($archive -split '-')[0] -notin $modules -or $archive -match 'debug-symbols') { continue }
    $url = "$repo/$($package.Name)/$($package.Version)$archive"
    $file = "$env:RUNNER_TEMP/$archive"
    Invoke-WebRequest $url -OutFile $file
    $hash = (Invoke-WebRequest "$url.sha1").Content.Trim().Split(' ')[0]
    if ((Get-FileHash $file -Algorithm SHA1).Hash -ne $hash) { throw "Invalid archive $archive" }
    7z x -y "-o$sdk" $file
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
  }
}
"CMAKE_PREFIX_PATH=$sdk" >> $env:GITHUB_ENV
