# ARE · Arequipa RescUE — Laboratorio 10

Simulador académico de emergencias, ambulancias, rutas y capacidad hospitalaria. **Aplicación nativa C++17 / Qt Widgets**, con persistencia local SQLite. No requiere Java, Maven, servidor web ni MySQL.

## Abrir y ejecutar

1. Instalar **Qt Creator** y un kit de escritorio **Qt 5.15 o Qt 6** con compilador C++17, Qt Widgets y Qt SQL (controlador **QSQLITE**).
2. Abrir **`ARE.pro`**, seleccionar el kit y pulsar **Compilar** y **Ejecutar**. Todo el programa se compila desde ese único proyecto.
3. En el primer inicio se crean cuatro ambulancias, tres hospitales y tres emergencias de demostración. Los siguientes inicios recuperan el estado guardado.

Con terminal del kit: `qmake ARE.pro`, `make -j4` (MinGW: `mingw32-make`), y ejecutar `ARE` (`ARE.exe` en Windows). Qt Creator suministra las rutas de bibliotecas de su kit. En Debian/Ubuntu, las dependencias equivalentes son `qtcreator qtbase5-dev qt5-qmake libqt5sql5-sqlite build-essential`.

Los entregables están en [entrega/](entrega/): informe PDF, anexos con cuestionario y guion, y presentación de seis diapositivas en PDF y PowerPoint editable.

## Uso y demostración

En **Despacho**, elegir EMG-00001 y despachar. Avanzar dos ticks, seleccionar la emergencia en **Emergencias** y registrar su llegada al incidente. El sistema reserva un hospital e inicia el traslado. Avanzar tres ticks y entregar el paciente. En **Cola hospitalaria**, dar de alta RES-00001. En **Reportes**, exportar CSV; en **Topología**, consultar N01–N06 y N01–N10 (sin conexión).

Para repetir una demo limpia sin borrar datos: agregar `--database /ruta/nueva/demo.sqlite` en los argumentos de ejecución de Qt Creator. La base habitual se ubica en `QStandardPaths::AppLocalDataLocation` y su ruta aparece en Inicio. No abrir el mismo archivo con la versión Java: son formatos independientes.

## Organización

- `include/` declara dominio, servicio, repositorio y presentación; `src/` contiene sus implementaciones C++.
- `resources/` reúne los estilos nativos. `ARE.pro` consolida toda la compilación.
- `docs/lab10/` contiene informe, cuestionario, correspondencia con la guía, guion y resultados de verificación.
- `docs/referencia-java/` conserva documentación histórica. El código Java original sigue disponible en `main` y en el historial; no forma parte del ejecutable nativo.

Persistencia: transacción SQLite `BEGIN IMMEDIATE`, revisión y rollback del estado completo. Las operaciones concurrentes se serializan por base. Esto sustituye el bloqueo por filas de MySQL; el objetivo es una demostración local, no un servidor de producción. Las categorías y la prioridad son simuladas; la prioridad es informativa y las colas conservan FIFO.

Verificación interna opcional: `ARE --verify` (bases temporales aisladas). No es un requisito adicional de la guía. Antes de exponer, compilar y probar el proyecto en **la laptop y el kit de Qt Creator que se usarán en clase**.

Repositorio de entrega: https://github.com/DelCastilloBrad/ProyectoFinalTO-Arequipa-RescUE/tree/entrega/lab10-cpp
