#!/usr/bin/env bash

# ==============================================================================
# Script para usar Antigravity CLI (agy) en PCs compartidas / laboratorios
# ==============================================================================
# Cómo ejecutarlo:
#   chmod +x agy-lab.sh
#   ./agy-lab.sh
#
# Uso desde USB (alternativa sin permisos de ejecución):
#   bash "/run/media/$USER/UBUNTU 26_0/agy-lab.sh"
# ==============================================================================

# Asegura que la carpeta donde se instala agy esté en el PATH
export PATH="$HOME/.local/bin:$PATH"

# Instala agy automáticamente si no está en la PC
if ! command -v agy &> /dev/null; then
    echo "Antigravity CLI (agy) no encontrado. Instalando..."
    curl -fsSL https://antigravity.google/cli/install.sh | bash

    if ! command -v agy &> /dev/null; then
        echo "Error: No se pudo instalar agy. Verifica tu conexión o si curl está instalado."
        exit 1
    fi
fi

# Garantiza que se cierre la sesión al salir (con /exit, Ctrl+C o por error)
cleanup() {
    if command -v agy &> /dev/null; then
        echo -e "\nCerrando sesión de Antigravity..."
        agy logout
    fi
}
trap cleanup EXIT

# Inicia sesión sin abrir el navegador normal (copia el enlace en modo incógnito)
BROWSER=echo agy login --no-browser && agy "$@"