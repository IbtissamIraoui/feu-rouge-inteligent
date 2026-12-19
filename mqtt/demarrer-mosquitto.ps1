# Lance (ou relance) le courtier MQTT Mosquitto du projet dans Docker, sur le port 1883.
# Utilisation : powershell -ExecutionPolicy Bypass -File mqtt\demarrer-mosquitto.ps1
$ErrorActionPreference = "Stop"
$conf = Join-Path $PSScriptRoot "mosquitto.conf"
$nom = "mosquitto-carrefour"

$existe = docker ps -a --filter "name=^$nom$" --format "{{.Names}}"
if ($existe) {
    docker start $nom | Out-Null
} else {
    docker run -d --name $nom --restart unless-stopped -p 1883:1883 `
        -v "${conf}:/mosquitto/config/mosquitto.conf:ro" eclipse-mosquitto:2 | Out-Null
}
docker ps --filter "name=^$nom$" --format "Mosquitto : {{.Status}} ({{.Ports}})"
$ip = (Get-NetIPConfiguration | Where-Object { $_.IPv4DefaultGateway } | Select-Object -First 1).IPv4Address.IPAddress
Write-Host ("Courtier MQTT : {0}:1883  (a mettre dans SECRET_MQTT_HOST de carrefour_esp32/secrets.h)" -f $ip)
