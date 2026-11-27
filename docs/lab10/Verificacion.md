# Verificación de la versión nativa

Fecha: 27/11/2026. Linux x86_64, compilador g++14, Qt 5.15. Proyecto ARE.pro compilado con qmake/make. Módulos Core, Gui, Widgets y Sql; controlador QSQLITE. No se usa Java ni MySQL.

## Resultados

```text
OK  Dijkstra: costo, desempate, origen=destino y nodo aislado
OK  Serialización completa sin pérdida
OK  Esquema desconocido se rechaza
OK  Preservación de especializadas y compatibilidad
OK  Flujo completo, reloj, rutas, entrega e idempotencia
OK  Selección supervisada inválida no cambia recursos y queda auditada
OK  Sin ruta ingresa a cola y conserva tick FIFO
OK  Cola FIFO y reserva de última cama tras alta
OK  Concurrencia: una ambulancia, dos solicitudes
OK  Concurrencia: dos reservas sobre una cama
OK  Cola preserva especializada para su grupo aunque BASIC ingresó antes
OK  Cola usa básica alcanzable aunque especializada tenga ID menor
OK  Entrega reevalúa automáticamente la ambulancia liberada
OK  Rollback revierte modificaciones parciales
OK  Guardas de catálogo y capacidad comprometida
OK  Reglas nuevas no reescriben clasificación histórica
OK  Eventos: orden, fallo atómico, reloj persistido y cancelación
OK  CSV: BOM, 18 columnas y filtros
RESULTADO 18 correctas, 0 fallidas
```

## Flujo desde controles Qt

```text
UI OK: registro, despacho, reloj, llegada, reserva, entrega, alta, CSV y ruta aislada.
```

Registro por formulario modal, despacho con botón, avance del reloj, selección de fila, llegada/reserva, entrega, alta y guardado CSV mediante QFileDialog. Consulta de N01-N10 y captura de las diez vistas. La repetición usa una base y un CSV nuevos para no detenerse en la confirmación de sobreescritura. La comprobación visual no reemplaza una prueba manual del kit de exposición.

## Revisión independiente

Dos revisores evaluaron el snapshot a53b954. Ambos reprodujeron la preferencia especializada perdida dentro de la cola y la falta de reevaluación al entregar/alta. Se contrastaron los hallazgos con Java y se corrigieron. Un revisor detectó además que MET-07 omitía reservas directas: ahora se cuentan con duración cero.

La segunda ronda sobre c17bbad confirmó esas correcciones. Detectó un caso adicional: una especializada con identificador menor podía usarse para una solicitud básica aunque hubiera una básica elegible. Se verificó contra la política original, se restauró la comprobación global de elegibilidad y se añadió una regresión específica, aprobada. No se inició una tercera ronda. El caso hospitalario comprueba la reasignación inmediatamente después del alta para que una llamada manual posterior no oculte el resultado.

## Límites

No se afirma rendimiento bajo carga, compatibilidad binaria entre sistemas ni apertura en Qt Creator en la laptop del usuario. No se importan datos MySQL. La interfaz usa operaciones síncronas y SQLite serializa escritores de la base; la espera por contención puede pausar la ventana. Los conflictos terminales se muestran al usuario y no se guardan si el archivo continúa bloqueado.

Para repetir verificaciones críticas: ARE --verify (bases temporales aisladas). Para inspección visual: ARE --database /ruta/demo-nueva.sqlite --ui-verify /ruta/evidencias-nuevas. Este último modo requiere una base demo sin uso y un CSV de destino inexistente. La guía no exige una cantidad de pruebas automatizadas.
