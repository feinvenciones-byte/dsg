# Expericiencia - efecto granular VST3, creado por Alejandro Feijoó

## Opción A: compilar en la nube (gratis, sin instalar programas)
1. Crea una cuenta en github.com y un repositorio nuevo.
2. "Add file > Upload files" y arrastra TODO el contenido de esta carpeta (incluida .github). Pulsa "Commit changes".
3. Abre la pestaña "Actions" y espera a que "Compilar Expericiencia" quede en verde.
4. Entra en esa ejecución y descarga "Expericiencia-VST3-Windows" (abajo, en Artifacts).
Si no aparece nada en Actions, la carpeta .github no se subió: usa "Add file > Create new file",
nómbralo .github/workflows/build.yml y pega el contenido de ese archivo.

## Opción B: compilar en tu PC
Instala Visual Studio 2022 Community (con "Desarrollo para el escritorio con C++"), CMake y Git.
Luego doble clic en compilar.bat (necesita internet la primera vez).

## Instalar en FL Studio
1. Copia la carpeta Expericiencia.vst3 a C:\Program Files\Common Files\VST3
2. FL Studio > Options > Manage plugins > Find installed plugins.
3. En el Mixer, añádelo en un slot de efectos.

## Uso
- Escenario: arrastra para mover posición (horizontal) y tamaño (vertical).
- Doble clic en una perilla: vuelve a su valor inicial.
- Congelar: atrapa el sonido que está sonando. Sincronizar: granos al tempo de FL.
- Filtro: a la izquierda corta agudos, a la derecha corta graves.
- LFO: elige destino y sube "LFO cant.".

JUCE se descarga al compilar y tiene su propia licencia (juce.com); revísala antes de vender o distribuir el plugin.
