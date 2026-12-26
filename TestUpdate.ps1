param([Parameter(Mandatory)][string]$Old, [Parameter(Mandatory)][string]$Candidate)
$ErrorActionPreference='Stop'
$oldPath=(Resolve-Path $Old).Path
if ((Get-Item $oldPath).VersionInfo.FileVersion -ne '3.0.0'){throw 'Expected 3.0.0 fixture'}
$root=(New-Item -ItemType Directory -Path ("build/test-"+[guid]::NewGuid())).FullName
Copy-Item src/UpdateCommon.h,src/ReleaseKey.h,src/ApplyUpdate.cpp,src/Updater.h,src/UpdateTests.cpp $root
Copy-Item -LiteralPath $Candidate -Destination "$root/GTAVIPresence.asi"
Copy-Item -LiteralPath "$Candidate.sig" -Destination "$root/GTAVIPresence.asi.sig"
$header="$root/UpdateCommon.h"
Set-Content $header ((Get-Content $header -Raw).Replace('current{3,0,1}','current{3,0,0}'))
Push-Location $root
try {
 '103 RCDATA "ApplyUpdate.exe"' | Set-Content Test.rc
 @"
@echo off
call "%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++20 /EHsc /MT ApplyUpdate.cpp /link /SUBSYSTEM:WINDOWS || exit /b 1
rc /nologo Test.rc || exit /b 1
cl /nologo /std:c++20 /EHsc /MT UpdateTests.cpp Test.res windowsapp.lib
"@ | Set-Content compile.cmd
 ./compile.cmd
 if($LASTEXITCODE){throw 'Compilation failed'}
} finally {Pop-Location}
$env:LOCALAPPDATA=$root
$log="$root/GTAVIPresence/update.log"
foreach($mode in 'decline','offline','missing','corrupt','disabled','older','same','wrong','tamper','cancel','valid'){
 $dir=(New-Item -Type Directory "$root/$mode").FullName
 $file="$dir/GTAVIPresence.asi"
 Copy-Item $oldPath $file
 & "$root/UpdateTests.exe" $dir $mode
 if($LASTEXITCODE){throw "Test failed $mode"}
 if($mode -in 'valid','tamper','cancel'){
  for($i=0;$i -lt 50;$i++){
   Start-Sleep -Milliseconds 100
   if((Test-Path $log) -and ((Get-Content $log -Raw) -match 'installed|cancelled')){break}
  }
  Get-Content $log
  if($i -ge 50){throw 'Helper timeout'}
  & "$root/UpdateTests.exe" $dir cleanup
  if($LASTEXITCODE){throw 'Cleanup failed'}
 }
 $expected=$oldPath
 if($mode -eq 'valid'){
  $expected=$Candidate
  if((Get-FileHash "$file.bak").Hash -ne (Get-FileHash $oldPath).Hash){throw 'Backup mismatch'}
 }
 if((Get-FileHash $file).Hash -ne (Get-FileHash $expected).Hash){throw "Mismatch for $mode"}
 "PASS $mode"
}

