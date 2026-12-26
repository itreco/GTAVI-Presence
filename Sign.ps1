param([string]$File = "$PSScriptRoot/GTAVIPresence.asi", [switch]$Init)
$ErrorActionPreference='Stop'
# Only the public verification key belongs in the source tree.
$private = Join-Path $PSScriptRoot '../PresenceSigning/release.dpapi'
$pub = Join-Path $PSScriptRoot 'src/ReleaseKey.h'
$ec = [Security.Cryptography.ECDsa]::Create([Security.Cryptography.ECCurve+NamedCurves]::nistP256)
try {
 if ($Init) {
  if ((Test-Path $private) -or (Test-Path $pub)) {throw 'Key already exists'}
  New-Item -ItemType Directory -Path (Split-Path $private) -Force | Out-Null
  $encrypted=[Security.Cryptography.ProtectedData]::Protect($ec.ExportPkcs8PrivateKey(),$null,'CurrentUser')
  [IO.File]::WriteAllBytes($private,$encrypted)
  $point=$ec.ExportParameters($false).Q
  Set-Content $pub ('inline constexpr unsigned char releasePoint[] = {'+(($point.X+$point.Y) -join ',')+'};')
  return
 }
 $raw=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($private),$null,'CurrentUser')
 $used=0
 $ec.ImportPkcs8PrivateKey($raw,[ref]$used)
 $point=$ec.ExportParameters($false).Q
 if (!(Get-Content $pub -Raw).Contains((($point.X+$point.Y) -join ','))) {throw 'Verification key mismatch'}
 $filePath=(Resolve-Path -LiteralPath $File).Path
 $sig=$ec.SignData([IO.File]::ReadAllBytes($filePath),[Security.Cryptography.HashAlgorithmName]::SHA256)
 [IO.File]::WriteAllBytes("$filePath.sig",$sig)
} finally {$ec.Dispose()}
