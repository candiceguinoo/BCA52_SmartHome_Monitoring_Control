$ErrorActionPreference = 'Stop'
$root='C:\Program Files\GrafanaLabs\grafana'
$src=Join-Path $PSScriptRoot 'SmartHome-Live.json'
$path=Join-Path $root 'conf\provisioning\dashboards\bca52-live.yaml'
$target=Join-Path $root 'conf\bca52-live'
if(Test-Path $path){throw 'A provider already exists. Inspect it before replacing it.'}
if((Get-Content -Raw $src|ConvertFrom-Json).metadata.name -ne 'bca52-live'){throw 'Unexpected dashboard UID'}
New-Item -ItemType Directory -Path $target -ErrorAction Stop|Out-Null
Copy-Item -LiteralPath $src -Destination $target
@"
apiVersion: 1
providers:
  - name: BCA52 Live
    orgId: 1
    type: file
    disableDeletion: true
    updateIntervalSeconds: 30
    allowUiUpdates: true
    options:
      path: '$target'
"@ |Set-Content -Encoding ASCII -Path $path
Restart-Service -Name Grafana
Start-Sleep -Seconds 5
(Invoke-RestMethod 'http://127.0.0.1:3000/api/health').database
