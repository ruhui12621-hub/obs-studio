$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
$root=(Resolve-Path stage).Path
foreach($p in 'bin\64bit\obs64.exe','core\obs-filters\data\fsr1.effect','core\win-dshow\data\obs-virtualcam-module64.dll','core\win-dshow\data\obs-virtualcam-module32.dll','bin\64bit\Qt6Core.dll','core\obs-browser\libcef.dll','bin\64bit\obs.dll'){
 if(!(Test-Path -LiteralPath (Join-Path $root $p))){throw $p}
}
$files=Get-ChildItem stage -File -Recurse
if($files.FullName -match '\\config\\obs-studio\\|\\basic\\profiles\\'){throw 'Unexpected profile'}
$remove=foreach($f in $files){
 $rel=[IO.Path]::GetRelativePath($root,$f.FullName).Replace('$','$$')
 'Delete "$INSTDIR\'+$rel+'"'
}
$remove+=foreach($d in (Get-ChildItem stage -Directory -Recurse|Sort-Object FullName -Descending)){
 'RMDir "$INSTDIR\'+[IO.Path]::GetRelativePath($root,$d.FullName).Replace('$','$$')+'"'
}
$remove|Set-Content remove-files.nsh -Encoding utf8BOM
& makensis.exe /V3 "/DREV=$($env:GITHUB_SHA.Substring(0,9))" setup.nsi
if($LASTEXITCODE){throw 'Packaging failed'}
