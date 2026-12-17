param([switch]$CheckOnly,[switch]$Open)
Set-Location -LiteralPath $PSScriptRoot
$ErrorActionPreference='Stop'
function Invoke-HomeRead([string]$sql,[string]$cred='telegraf-smarthome-token'){
 $c=Import-Clixml "$HOME\$cred.xml"
 $payload=@{db='smarthome';q=$sql;format='json'}|ConvertTo-Json -Compress
 try{Invoke-RestMethod -Uri 'http://127.0.0.1:8181/api/v3/query_sql' -Method Post -Headers @{Authorization=('Bearer '+$c.GetNetworkCredential().Password)} -ContentType 'application/json' -Body $payload -TimeoutSec 12 -ErrorAction Stop}
 catch{Write-Host ('Query HTTP status '+[int]$_.Exception.Response.StatusCode);return}
}
$sql='SELECT room_id,device_id,COUNT(*) AS n,MAX(time) AS seen FROM smart_home_telemetry GROUP BY room_id,device_id ORDER BY room_id'
function Test-LocalListener([int]$port){return [bool]([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners()|Where-Object Port -eq $port)}

if(!$CheckOnly){
if(!(Test-Path C:\InfluxDB\data\smarthome-node\catalog) -or !(Test-Path C:\InfluxDB\data\smarthome-node\dbs)){throw 'Existing catalog not located'}
if(!(Get-Process influxdb3 -ErrorAction SilentlyContinue) -and !(Test-LocalListener 8181)){
$p=Start-Process -WindowStyle Hidden -PassThru -WorkingDirectory 'C:\InfluxDB' -FilePath 'C:\InfluxDB\influxdb3.exe' -ArgumentList 'serve --node-id smarthome-node --object-store file --data-dir C:\InfluxDB\data --http-bind 127.0.0.1:8181'
"Started InfluxDB PID $($p.Id)"
}
foreach($i in 1..30){if(Test-LocalListener 8181){break};Start-Sleep -Milliseconds 500}
if(!(Test-LocalListener 8181)){throw 'Port not ready'}

if(!(Test-LocalListener 8181)){throw 'InfluxDB not listening'}
$rows=Invoke-HomeRead $sql
if(!$rows){throw 'Existing data check failed'}
$t=Get-Process telegraf -ErrorAction SilentlyContinue
if(!$t){
 $m=Import-Clixml "$HOME\telegraf-mqtt-credentials.xml"
 $c=Import-Clixml "$HOME\telegraf-smarthome-token.xml"
 try{
 $env:MQTT_USERNAME=$m.UserName
 $env:MQTT_PASSWORD=$m.GetNetworkCredential().Password
 $env:INFLUX_TOKEN=$c.GetNetworkCredential().Password
 $t=Start-Process -WindowStyle Hidden -PassThru -WorkingDirectory 'C:\Telegraf\telegraf-1.40.4' -FilePath 'C:\Telegraf\telegraf-1.40.4\telegraf.exe' -ArgumentList '--config C:\Telegraf\config\smarthome.conf'
 }finally{$env:MQTT_USERNAME=$null;$env:MQTT_PASSWORD=$null;$env:INFLUX_TOKEN=$null}
}
if(!$t.HasExited){Start-Sleep -Milliseconds 400}
if(!(Get-Process -Id $t.Id -ErrorAction SilentlyContinue)){throw 'Collector stopped'}
"Collector PID $($t.Id)"
if(!(Get-Process php -ErrorAction SilentlyContinue) -and !(Test-LocalListener 8080)){
 try{
 $env:INFLUX_TOKEN=(Import-Clixml "$HOME\telegraf-smarthome-token.xml").GetNetworkCredential().Password
 $p=Start-Process -WindowStyle Hidden -PassThru -FilePath 'C:\xampp\php\php.exe' -WorkingDirectory (Resolve-Path database-viewer).Path -ArgumentList '-S 127.0.0.1:8080'
 "Viewer PID $($p.Id)"
 }finally{$env:INFLUX_TOKEN=$null}
}
Start-Sleep -Seconds 1

 if((Get-Service Grafana).Status -ne 'Running'){Start-Service Grafana;Start-Sleep -Seconds 5}
}
$issues=0
function Test-DemoStatus($ok,$label){
 if($ok){"OK  $label"}else{$script:issues++;Write-Warning "CHECK  $label"}
}
$profile=[Windows.Networking.Connectivity.NetworkInformation,Windows.Networking.Connectivity,ContentType=WindowsRuntime]::GetInternetConnectionProfile()
Test-DemoStatus ($profile -and $profile.GetNetworkConnectivityLevel() -eq 'InternetAccess') 'Internet upstream'
Test-DemoStatus (Get-NetIPAddress -IPAddress 192.168.137.1 -ErrorAction SilentlyContinue) 'Windows Mobile hotspot 192.168.137.1'
$ip=Get-NetNeighbor -AddressFamily IPv4 -ErrorAction SilentlyContinue |Where-Object {$_.LinkLayerAddress -eq '3C-0F-02-D3-ED-E0' -and $_.IPAddress -like '192.168.137.*'} |Select-Object -ExpandProperty IPAddress
$found=$false
foreach($addr in $ip){
 $status=curl.exe --noproxy '*' --max-time 2 -s -o NUL -w '%{http_code}' "http://$addr/api/v1/telemetry"
 if($status -eq '405'){$found=$true;break}
}
Test-DemoStatus $found 'Living Room HTTP gateway'
Test-DemoStatus ((Get-Process telegraf -ErrorAction SilentlyContinue).Count -eq 1) 'One Telegraf process'
foreach($port in 8181,3000,8080){Test-DemoStatus (Test-LocalListener $port) "Local listener $port"}
try{$healthy=(Invoke-RestMethod http://127.0.0.1:3000/api/health -TimeoutSec 4).database -eq 'ok'}catch{$healthy=$false}
Test-DemoStatus $healthy 'Grafana database'
try{$html=(Invoke-WebRequest -UseBasicParsing http://127.0.0.1:8080/ -TimeoutSec 5).Content}catch{$html=''}
Test-DemoStatus (([regex]::Matches($html,'class="room-card"')).Count -eq 4) 'PHP viewer room cards'
$seen=Invoke-HomeRead "SELECT room_id,device_id,max(time) AS seen FROM smart_home_telemetry WHERE time > now() - INTERVAL '10' SECOND GROUP BY room_id,device_id"
$devices='esp32-kitchen-01','esp32-bathroom-01','esp32s3-bedroom-01','esp32s3-livingroom-01'
foreach($i in 1..4){
 $device=$devices[$i-1]
 Test-DemoStatus ($seen|Where-Object {$_.room_id -eq $i -and $_.device_id -eq $device}) "$device received through EMQX and InfluxDB within 10 seconds"
}
if($Open){
 Start-Process 'http://localhost:3000/d/bca52-live?from=now-5m&to=now&refresh=5s'
 Start-Process 'http://127.0.0.1:8080/'
}
if($issues){throw "Check Internet, hotspot, board power and services. Recheck after startup."}

