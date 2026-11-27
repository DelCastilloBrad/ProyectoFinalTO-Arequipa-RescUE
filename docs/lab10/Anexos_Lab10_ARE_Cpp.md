# Anexos · Laboratorio 10

**ARE · Arequipa RescUE · Grupo 2 · C++17 / Qt Widgets**

Repositorio: https://github.com/DelCastilloBrad/ProyectoFinalTO-Arequipa-RescUE/tree/entrega/lab10-cpp

Cuestionario, avances, correspondencia de entregables y guion de exposición. Complementa el informe técnico de cinco secciones.

---
## A. Cuestionario

### 1. ¿Por qué justificar un patrón en términos de mantenibilidad, escalabilidad, reutilización y flexibilidad, y no solo nombrarlo?

Nombrar un patrón no demuestra que haya resuelto un problema. Debemos explicar qué responsabilidades separa, qué cambio facilita y qué costo introduce. En ARE, MVC permite modificar las columnas de una tabla sin cambiar la reserva de hospitales; Adapter mantiene el SQL fuera de Service. Esto justifica mantenibilidad y flexibilidad con ejemplos verificables. La escalabilidad requiere además evaluar almacenamiento y concurrencia: usar un patrón no elimina el límite de un escritor de SQLite.

### 2. ¿Qué diferencia hay entre documentar qué hace y por qué se diseñó así?

Documentar qué hace describe funciones visibles, como registrar una emergencia o exportar un CSV. Documentar por qué explica decisiones y alternativas: reservamos una plaza antes del traslado para evitar llegar a un hospital lleno; separamos Repository de SqliteRepository para que las reglas no dependan del SQL. Ambas explicaciones se complementan, porque un futuro integrante necesita conocer el comportamiento y las razones que debe preservar al modificarlo.

### 3. ¿Qué ventaja ofrece src/include dentro de un único proyecto frente a archivos sueltos y ejecutables por laboratorio?

Permite identificar declaraciones e implementaciones, compilar todo con la misma configuración y reducir versiones incompatibles de una clase. En ARE, abrir ARE.pro permite construir dominio, servicio, infraestructura y vistas juntos. Un cambio en Hospital se verifica dentro del ciclo completo de atención. El README indica los pasos de ejecución y evita que cada integrante reconstruya dependencias a partir de archivos aislados.

### 4. ¿Qué conceptos de los laboratorios 01–09 se identifican con claridad en el código?

Identificamos clases y encapsulación en Emergency, Ambulance y Hospital; herencia en MainWindow y TableModel; polimorfismo en Repository y SqliteRepository; plantillas en WeightedGraph; colecciones y algoritmos en Dijkstra y las colas; excepciones en ValidationError; y eventos en señales y slots. La separación entre presentación, aplicación y dominio permite combinar esos conceptos. La evidencia concreta está en include/ y src/ y se detalla en la sección 3 del informe; no se atribuye un concepto a un laboratorio específico sin contrastar sus guías.

### 5. ¿Qué patrón resultó más útil entre Factory Method, Observer y MVC, y por qué?

MVC resultó más útil para organizar el conjunto del proyecto, porque la interfaz tiene diez pantallas y comparte reglas que deben ejecutarse igual en todas ellas. Controller delega en Service, mientras MainWindow y TableModel presentan los resultados. Observer complementa esta estructura mediante changed y message, evitando que el controlador conozca cada tabla. No afirmamos Factory Method porque el programa no tiene la jerarquía de creadores y productos que justificaría ese patrón.

## B. Avances solicitados

### Avance 1 · Introducción y análisis del problema

Se delimitó el simulador académico, sus recursos finitos y las condiciones para atender una emergencia. Se explicó por qué equipamiento, rutas, disponibilidad y capacidad deben evaluarse juntos, conservando las reglas funcionales del proyecto previo.

### Avance 2 · Conceptos aplicados

Se localizaron encapsulación, herencia, polimorfismo, plantillas y manejo de errores en clases y funciones C++. Se relacionó cada concepto con un comportamiento verificable y se distinguieron las enumeraciones de estado del patrón State.

### Avance 3 · Patrones de diseño

Se justificaron MVC, Observer y Adapter a partir de sus participantes reales y de los cambios que facilitan. Se explicaron sus beneficios de mantenimiento y reutilización, sin atribuirles una escalabilidad que depende también de la persistencia.

### Avance 4 · Organización y compilación

Se consolidó todo el programa nativo en ARE.pro, con declaraciones en include/, implementaciones en src/ y estilos en resources/. El README reúne los requisitos y una demo breve; la documentación Java se conserva como referencia histórica.

### Avance 5 · Conclusiones y preparación de la exposición

Se redactaron aprendizajes, dificultades de la migración y soluciones comprobadas. El informe y las seis diapositivas presentan la misma versión C++, con guion de seis minutos y un recorrido de demostración reproducible.

## C. Correspondencia con la guía

| Solicitud de la guía | Entregable o evidencia | Tratamiento de material previo |
|---|---|---|
| Informe con cinco secciones | Informe_Lab10_ARE_Cpp.pdf y fuente Markdown | Se reutiliza el problema y las reglas; se actualizan arquitectura, clases y resultados. |
| Proyecto C++17 en Qt Creator | ARE.pro, include/, src/, resources/ | El Java original se preserva en main e historial; se porta la lógica operativa. |
| README breve | README.md de la raíz | Se reemplazan instrucciones Java por apertura y demo nativas. |
| Patrones justificados | Sección 4 y diapositiva 5 | Se conservan ideas válidas y se señalan participantes C++ reales. |
| Cinco a seis diapositivas | Presentacion_Lab10_ARE_Cpp.pptx y PDF, seis láminas | Se reduce el PDF original de catorce láminas y se actualiza el contenido técnico. |
| Repositorio en portada y primera lámina | URL del fork y rama nativa en ambos archivos | Se incorpora el enlace directo a la entrega C++. |
| Cuestionario | Anexo A | Se redactan respuestas vinculadas al código de esta entrega. |
| Explicación breve por avance | Anexo B | Se sintetizan los cinco avances, en un párrafo corto cada uno. |
| Demostración funcionando | Recorrido D y evidencias E | Se ejecutó en Linux con Qt 5.15; falta repetir en la laptop y kit del grupo. |
| Referencias IEEE | Referencias del informe | Se citan guía, patrones, documentación Qt y transacciones SQLite. |

Los informes anteriores y el manual Java contienen material útil, pero sus dependencias, nombres de clases y resultados no describen este ejecutable. Por eso se conserva el material histórico y se entrega un informe coherente con la migración. No se incorporan como nuevas funciones características que no estaban operativas en la base, como combustible o hilos por ambulancia.

## D. Guion y demostración de seis minutos

### Distribución del tiempo

| Tiempo | Lámina o acción | Mensaje central |
|---|---|---|
| 0:00–0:20 | Portada | Presentar el grupo y señalar el enlace al código nativo. |
| 0:20–0:55 | Introducción | Explicar qué ciclo simula ARE y el objetivo académico. |
| 0:55–1:35 | Análisis del problema | Equipamiento, rutas, recursos limitados y C = R + O + D. |
| 1:35–2:20 | Conceptos aplicados | Mostrar clases, contrato Repository y grafo genérico. |
| 2:20–3:10 | Patrones de diseño | Explicar MVC, Observer y Adapter con un cambio concreto. |
| 3:10–3:35 | Conclusiones | Migración, organización y dificultades resueltas. |
| 3:35–6:00 | Programa compilado | Despacho, entrega, alta, CSV y ruta aislada. |

### Texto orientativo por sección

Portada: “Somos el grupo 2 y presentamos Arequipa RescUE. El enlace abre nuestra rama de entrega, donde están el proyecto Qt y la documentación final.”

Introducción: “ARE simula el ciclo de una emergencia con recursos ficticios. Para este laboratorio consolidamos el programa en C++17 y Qt Widgets, manteniendo la clasificación, los despachos, las rutas y la gestión hospitalaria del proyecto.”

Análisis: “La unidad más cercana puede no ser compatible o estar ocupada. Además, antes de trasladar al paciente reservamos una plaza hospitalaria. La capacidad siempre se distribuye entre reservadas, ocupadas y disponibles. Si faltan recursos o ruta, conservamos la solicitud en su cola.”

Conceptos: “Las entidades encapsulan sus cambios de estado. Repository define operaciones virtuales que SqliteRepository implementa. WeightedGraph es nuestra plantilla C++ para Dijkstra. La herencia de Qt permite presentar las tablas sin introducir una jerarquía artificial de ambulancias.”

Patrones: “MVC separa los controles de las reglas. Observer actualiza las pantallas mediante señales y slots. Adapter mantiene el SQL dentro de la infraestructura. Así podemos modificar una tabla sin tocar la reserva de una cama y comprobar el servicio sin abrir ventanas.”

Conclusiones: “La dificultad principal fue migrar la lógica Java y conservar las reglas. Lo resolvimos separando responsabilidades y verificando los recorridos críticos. Todo el programa se compila desde ARE.pro. Ahora mostraremos el ciclo completo y un destino sin conexión.”

### Recorrido de demostración

Antes de clase, abrir ARE.pro en Qt Creator, seleccionar el kit instalado, compilar y ejecutar. Para empezar con datos originales sin borrar información, usar un archivo nuevo con --database en los argumentos de ejecución. La pantalla Inicio muestra la ruta y el reloj. Preparar también el PDF y el enlace al repositorio; no depender de descargar herramientas durante la exposición.

1. En Despacho, seleccionar EMG-00001 y pulsar Despacho automático. Mostrar que la unidad asignada es especializada y que se guardó la ruta A.
2. Avanzar dos ticks. En Emergencias, seleccionar la fila y registrar Llegada al incidente. Mostrar la reserva y el inicio del traslado.
3. Avanzar tres ticks. Volver a seleccionar la fila y pulsar Entregar paciente. En Hospitales, señalar una plaza ocupada; la ambulancia ya está liberada o reasignada si había cola compatible.
4. En Cola hospitalaria, seleccionar RES-00001 y registrar su alta. Mostrar la plaza liberada o reservada de inmediato por una emergencia en espera.
5. En Reportes, exportar CSV y explicar sus filtros. En Inicio, mostrar el tiempo de respuesta de dos ticks para el caso cerrado.
6. En Topología, elegir N01 y N10. El sistema informa ausencia de conexión. Si queda tiempo, despachar EMG-00003 para mostrar la cola sin ruta y consultar su detalle.

Los identificadores indicados corresponden a una base demo nueva. Si se registraron emergencias previamente, seleccionar las filas reales y no asumir que una reserva nueva tendrá el mismo número. Un tick es una unidad lógica; avanzar el reloj no mueve automáticamente una ambulancia sin una acción o evento de llegada.

## E. Verificación y alcance real

Se ejecutaron dieciocho casos internos sobre bases temporales: rutas y empates, serialización, rechazo de esquema desconocido, preservación de equipamiento, ciclo completo, selección inválida, colas, reserva de la última cama, dos carreras concurrentes, rollback, guardas de edición, clasificación histórica, eventos, exportación y regresiones de reevaluación automática. El registro completo acompaña al código en docs/lab10/Verificacion.md.

La comprobación visual recorre los controles de registro, despacho, reloj, llegada, reserva, entrega, alta y exportación, y consulta un destino aislado. Las capturas corresponden al ejecutable C++ real. Se compiló con qmake/make y Qt 5.15 en Linux; no se afirma haber abierto Qt Creator en la laptop del grupo. Qt 6 se contempla en el proyecto, pero la ejecución registrada corresponde a Qt 5.15.

La guía exige un programa compilado y probado para la demostración, no una cantidad de pruebas automatizadas. Los casos internos son una herramienta de verificación de la migración. El grupo debe repasar y explicar las respuestas del cuestionario y las decisiones del código, tal como pide la rúbrica sobre comprensión propia.
