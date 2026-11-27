# ARE · Arequipa RescUE

**UNIVERSIDAD NACIONAL DE SAN AGUSTÍN DE AREQUIPA**

Facultad de Ingeniería de Producción y Servicios · Escuela Profesional de Ingeniería de Sistemas

**Tecnología de Objetos · Laboratorio 10 · Informe técnico final · Grupo 2**

Choque Quispe Eduardo Jhosue · Del Castillo Montoya Christopher Brad · Mendoza Contreras Giovani · Navarro Quispe Henry Alex · Oliva Valdivia David Alexander

**Repositorio de entrega:** https://github.com/DelCastilloBrad/ProyectoFinalTO-Arequipa-RescUE/tree/entrega/lab10-cpp

Versión nativa C++17 y Qt Widgets · Arequipa, 27 de noviembre de 2026

---
## 1. Introducción

Arequipa RescUE (ARE) es un simulador académico del ciclo de atención de emergencias. Representa el registro de incidentes, la asignación de ambulancias compatibles y la gestión de plazas hospitalarias en una topología simplificada de Arequipa. Permite observar qué ocurre cuando los recursos están ocupados o un destino no tiene conexión, manteniendo la trazabilidad de las decisiones.

El objetivo de esta entrega es consolidar los conceptos de Tecnología de Objetos en un programa C++17 que compile desde un único proyecto de Qt Creator. El repositorio recibido utilizaba Java, Spring y MySQL. Para ajustarlo a la guía, se trasladaron el dominio y los casos de uso a C++, se construyó una interfaz Qt Widgets y se reorganizaron declaraciones e implementaciones en include/ y src/. Esta versión ejecuta toda su lógica localmente.

La solución preserva el alcance funcional del proyecto: clasificación determinista, catálogos, despacho automático y supervisado, dos colas FIFO, rutas Dijkstra, reservas, entrega y alta simulada, escenarios por eventos, métricas y exportación. Usa datos ficticios y costos lógicos; no pretende representar tiempos de desplazamiento reales ni decisiones clínicas. La base SQLite nueva es independiente de la base MySQL anterior, que no se convierte ni modifica.

Como continuidad de los laboratorios 08 y 09, se mantienen la separación de responsabilidades y la explicación de los patrones mediante participantes concretos. Se reutilizan las reglas funcionales y la topología del repositorio; los detalles de Spring y las cifras de pruebas Java se conservan solamente como referencia histórica, sin atribuirlos al ejecutable nativo.

## 2. Análisis del problema

### 2.1 Problema y restricciones

Asignar la unidad más cercana no basta. La ambulancia debe estar disponible, contar con equipamiento compatible y tener una ruta hasta el incidente. Una unidad básica no atiende una necesidad especializada. Para necesidades básicas, se prefieren unidades básicas elegibles y solo se usan especializadas cuando no hay básicas disponibles con ruta. Entre candidatas se ordena por costo mínimo y, ante empate, identificador.

Cada categoría ficticia determina prioridad informativa y equipamiento requerido. La prioridad no cambia el orden FIFO de las colas ni desplaza la preservación de especializadas. Cada emergencia conserva la versión de reglas utilizada, por lo que publicar nuevas reglas no reescribe su clasificación. El grafo contiene diez nodos y doce aristas positivas no dirigidas. N10 permanece aislado como caso de falta de ruta.

La atención tiene siete estados: registrada, espera de ambulancia, asignada, en el incidente, espera de hospital, en traslado y completada. Registrar la llegada intenta reservar un hospital y puede pasar inmediatamente de en el incidente a en traslado o espera de hospital. Si falta un recurso, se conserva la emergencia y su tick de entrada en cola. La evaluación respeta FIFO por tick e identificador dentro del grupo compatible. Una unidad especializada atiende primero emergencias especializadas alcanzables; luego puede atender básicas. Entrega y alta reevalúan automáticamente la cola del recurso liberado.

### 2.2 Consistencia y recursos compartidos

La capacidad de cada hospital cumple **C = R + O + D**: capacidad total, plazas reservadas, ocupadas y disponibles. La reserva descuenta disponibilidad antes del traslado. Entregar el paciente transforma una reserva en ocupación y libera la ambulancia. El alta libera la cama; es una operación separada de la entrega. Repetir una entrega o un alta ya registrada informa el resultado previo sin duplicar cambios.

Una transacción SQLite carga el estado, ejecuta el caso de uso, comprueba invariantes y confirma la nueva revisión. Ante un error revierte las modificaciones. BEGIN IMMEDIATE serializa las escrituras de la base y evita asignar el mismo recurso dos veces. SQLite admite un escritor simultáneo [5]; esta elección facilita la entrega local, aunque no replica el bloqueo por filas de MySQL ni su capacidad como servidor.

El reloj global solo avanza y queda persistido. Los eventos se ordenan por tick local, tipo y secuencia. Si una acción de evento falla, se revierte esa acción y se registra FAILED, conservando el avance del reloj. Completar el escenario cancela explícitamente sus eventos pendientes. Mientras existe un escenario activo se bloquea la edición de catálogos y la publicación de reglas para conservar las condiciones experimentales.

### 2.3 Solución y organización

El ejecutable ofrece diez vistas: Inicio, Emergencias, Ambulancias, Hospitales, Despacho, Cola hospitalaria, Simulación, Reportes, Topología y Reglas. La interfaz invoca Controller, que coordina Service; el servicio trabaja con las entidades y el puerto Repository. SqliteRepository implementa la persistencia y TableModel adapta los datos a QTableView.

El archivo ARE.pro declara todos los fuentes y recursos, habilita C++17 y enlaza Qt Core, Gui, Widgets y Sql. include/ reúne contratos y declaraciones; src/ organiza implementaciones por dominio, aplicación, infraestructura y presentación. resources/ contiene el estilo visual. El README explica requisitos, apertura, ejecución y una demostración reproducible. La documentación Java anterior se identifica como histórica en docs/referencia-java/.

## 3. Conceptos aplicados

### 3.1 Evidencia en el código

| Concepto | Participantes y ubicación | Aplicación en ARE |
|---|---|---|
| Encapsulación | Ambulance, Hospital y Emergency, include/domain/Domain.h | Los datos se consultan mediante referencias constantes y cambian mediante operaciones que validan el estado. |
| Clases y composición | Snapshot, Service y MainWindow | El estado reúne recursos; el servicio coordina entidades sin mezclar reglas con controles visuales. |
| Herencia | MainWindow : QMainWindow; TableModel : QAbstractTableModel; ValidationError : std::runtime_error | Se reutiliza la infraestructura Qt y se especializan errores del dominio. |
| Polimorfismo dinámico | Repository y SqliteRepository | Service utiliza un contrato virtual; la infraestructura concreta puede sustituirse respetando load y transact. |
| Plantillas C++ | WeightedGraph<Key, Cost>, include/domain/WeightedGraph.h | Dijkstra trabaja con una representación genérica; ARE la instancia con QString y costo int. |
| Colecciones y ordenación | std::map, std::priority_queue, QVector y std::sort | Se identifican recursos, se calcula el costo mínimo y se mantiene el orden determinista de candidatos y colas. |
| Excepciones y recursos | require, ValidationError, Connection y try/catch | Se rechazan transiciones inválidas; el adaptador revierte transacciones y libera conexiones por RAII. |
| Eventos y señales | Controller::changed/message y QObject::connect | Las vistas actualizan tablas y mensajes al terminar una operación. |

La herencia se utiliza donde existe un contrato real. No se añade una jerarquía artificial de ambulancias para enumerar un concepto del curso. Los estados se representan mediante enumeraciones y métodos validados; ello no equivale por sí solo al patrón State de GoF. Tampoco se presenta una función de creación como Factory Method sin una jerarquía de creadores.

### 3.2 Algoritmos, persistencia y resultados

WeightedGraph utiliza una cola de prioridad y distancias acumuladas. Descarta caminos de mayor costo, registra predecesores y reconstruye la ruta al destino. Una ruta al propio nodo tiene costo cero; un destino desconectado produce ausencia de ruta. Los tramos A y B se guardan con sus nodos, costo y tick para explicar decisiones históricas aunque cambie la ubicación posterior de la ambulancia.

Las siete métricas consideran espera de ambulancia, respuesta, atención, atenciones completadas, utilización de flota, conflictos y reintentos persistidos, y espera hospitalaria. Las reservas directas aportan cero a la espera hospitalaria. Los promedios temporales usan intervalos cerrados y muestran cuántos siguen abiertos. La utilización usa los ticks ocupados frente al horizonte global y la flota actual. Un reloj cero muestra ausencia de horizonte en lugar de dividir entre cero.

La exportación contiene dieciocho columnas CSV, comillas escapadas, saltos CRLF y UTF-8 con BOM. Estado, prioridad y rango inclusivo de tick de registro filtran tanto la tabla como el archivo. QSaveFile confirma la escritura al finalizar. El historial de operaciones e intentos permite distinguir un rechazo funcional de una operación completada.

Se compiló y ejecutó el proyecto con Qt 5.15 en Linux mediante qmake y make. La verificación interna aprobó dieciocho casos críticos, incluidos flujo completo, persistencia al reabrir, rollback, concurrencia sobre una ambulancia y una cama, clasificación histórica y orden de eventos. La comprobación de interfaz aprobó registro, despacho, reloj, llegada, reserva, entrega, alta, CSV y destino aislado; también se capturaron las diez vistas. Estos resultados corresponden exclusivamente al código C++ de esta entrega.

La validación no sustituye la compilación en la laptop de exposición ni demuestra rendimiento bajo carga. La apertura y ejecución desde el IDE de Qt Creator en esa laptop debe comprobarse antes de la clase. El adaptador reescribe un estado completo y las operaciones de interfaz son síncronas; durante contención puede existir una pausa. No se implementan hilos por ambulancia ni simulación de combustible, características que no estaban operativas en la base recibida.

## 4. Patrones de diseño

### 4.1 MVC y Model/View de Qt

El patrón principal separa las decisiones del negocio de los controles visibles. MainWindow presenta formularios y tablas; Controller recibe acciones y centraliza sus resultados; Service y las entidades forman el modelo de aplicación. En las tablas, TableModel y QTableView emplean la arquitectura Model/View de Qt, que combina aspectos de vista y controlador mediante delegados [3]. No se confunde el modelo de presentación con la base de datos.

Esta separación mejora la mantenibilidad: cambiar columnas o estilos no obliga a modificar la reserva de una cama. Favorece la reutilización, porque las verificaciones llaman al mismo Service sin abrir ventanas. La flexibilidad aparece al poder agregar otra presentación sobre el servicio; ello no garantiza por sí solo escalabilidad de infraestructura. El repositorio y sus límites transaccionales determinan esa última capacidad.

### 4.2 Observer mediante señales y slots

Controller emite changed después de una operación y message para comunicar el resultado. MainWindow se suscribe con QObject::connect y actualiza las tablas, métricas y avisos. Qt permite que un emisor notifique sin conocer qué receptores están conectados [4]. Las señales del modelo también notifican cambios a QTableView.

El beneficio es reducir el acoplamiento entre ejecución y presentación: el controlador no necesita localizar celdas ni conocer la distribución visual. Agregar un receptor de registro o una vista adicional no cambia la operación del dominio. Para evitar inconsistencias, la actualización siempre vuelve a cargar el estado confirmado del repositorio.

### 4.3 Adapter y puerto de persistencia

Repository declara load y transact. SqliteRepository traduce esas operaciones a conexiones QtSql, transacciones y serialización JSON. Service depende del contrato; no contiene consultas SQL. Esta adaptación permite cambiar la tecnología de almacenamiento sin alterar las reglas de elegibilidad, aunque una sustitución exige preservar atomicidad, validación e integridad, y no solo cambiar el nombre de la clase.

La migración muestra la utilidad práctica del límite: las reglas se conservaron al pasar de un backend Java/MySQL a un ejecutable C++/SQLite. Se documenta el cambio en ADR-L10-migracion-nativa.md. El adaptador local privilegia facilidad de ejecución para el laboratorio; su bloqueo global y el crecimiento del historial limitan una eventual ampliación a muchos usuarios.

## 5. Conclusiones

La consolidación permitió aplicar encapsulación, herencia, polimorfismo, plantillas y manejo de errores en un mismo programa ejecutable. Relacionar cada concepto con una clase o una operación concreta resultó más útil que enumerar características del lenguaje: explica por qué una asignación inválida se rechaza y dónde se conserva la capacidad hospitalaria.

La principal dificultad fue adaptar una solución Java al formato C++17 y Qt solicitado sin perder las reglas operativas. Se resolvió separando dominio, casos de uso, persistencia y presentación, portando las rutas y colas y comprobando los recorridos críticos. La base nativa se mantuvo separada para preservar los datos anteriores y hacer explícita la diferencia tecnológica.

MVC, Observer y Adapter aportaron beneficios verificables: las pantallas cambian sin trasladar reglas, las notificaciones actualizan la presentación y el servicio utiliza un contrato de almacenamiento. Su utilidad depende del problema que resuelven; introducir patrones adicionales sin participantes ni responsabilidades claras habría dificultado la explicación y el mantenimiento.

La organización include/src y un único ARE.pro simplifican la compilación y la revisión del proyecto. El informe, las seis diapositivas y la demostración se basan en la versión nativa ejecutada. El paso previo a exponer es repetir la compilación y el flujo de demostración en Qt Creator con el equipo y kit que el grupo llevará al aula.

### Referencias

[1] Universidad Nacional de San Agustín de Arequipa, Escuela Profesional de Ingeniería de Sistemas, “Guía de laboratorio 10: Tecnología de Objetos,” material del curso, 2026.

[2] E. Gamma, R. Helm, R. Johnson y J. Vlissides, Design Patterns: Elements of Reusable Object-Oriented Software. Addison-Wesley, 1994.

[3] The Qt Company, “Model/View Programming,” Qt Documentation. [En línea]. Disponible: https://doc.qt.io/qt-6/model-view-programming.html. [Consulta: 27-nov-2026].

[4] The Qt Company, “Signals & Slots,” Qt Documentation. [En línea]. Disponible: https://doc.qt.io/qt-6/signalsandslots.html. [Consulta: 27-nov-2026].

[5] SQLite, “Transaction,” SQLite Documentation. [En línea]. Disponible: https://www.sqlite.org/lang_transaction.html. [Consulta: 27-nov-2026].

[6] The Qt Company, “Variables,” qmake Manual. [En línea]. Disponible: https://doc.qt.io/qt-6/qmake-variable-reference.html. [Consulta: 27-nov-2026].
