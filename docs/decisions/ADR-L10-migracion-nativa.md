# ADR L10 · Aplicación C++17 y Qt nativa

Estado: implementación dentro de la migración expresamente solicitada por el usuario el 27/11/2026. La elección concreta de SQLite es una decisión técnica de implementación, documentada para revisión.

## Contexto
La guía exige C++17 y un único proyecto Qt Creator con include/src y .pro. El repositorio base contiene Java/Spring/MySQL. El cliente WebEngine anterior preserva la web, pero no consolida la lógica en C++.

## Decisión y consecuencias
Se porta el dominio y los casos de uso a C++17, se presenta con Qt Widgets y se utiliza una base SQLite nativa nueva. No se conecta, convierte ni elimina la base MySQL existente. La rama main conserva Java y el historial. QtSql se encapsula en SqliteRepository detrás de Repository.

Cada escritura obtiene BEGIN IMMEDIATE, carga el estado JSON versión 1, ejecuta la operación, valida invariantes, actualiza la revisión y confirma. Ante un error, rollback. Las conexiones son independientes por operación/hilo. SQLite serializa escritores de la base, con espera de tres segundos y reintentos acotados (despacho automático 4, supervisado 1, reserva/entrega/alta 3). La interfaz ejecuta operaciones breves en su hilo; el bloqueo puede pausar la interfaz durante contención, límite conocido del prototipo. No hay un hilo por ambulancia.

Esto conserva la consistencia, pero no replica la granularidad de bloqueo por filas ni la escala de un servidor MySQL. El estado completo se reescribe: apropiado para el conjunto académico pequeño, con costo creciente al aumentar el historial. No hay importación automática de datos Java. Los conflictos terminales de almacenamiento se muestran sin persistir auditoría si la base sigue bloqueada; MET-06 cuenta solo reintentos de operaciones críticas que pudieron guardarse.

## Diferencias explícitas respecto del original
El cierre de un escenario marca CANCELLED sus eventos pendientes para que no queden como ejecutables. El evento EMERGENCY_REGISTRATION es un marcador de una emergencia ya existente, no genera un segundo registro. La prioridad simulada continúa siendo informativa; las colas son FIFO.

## Evidencia
La verificación interna ejercita flujo completo, persistencia, rollback, concurrencia sobre una ambulancia y una cama, reglas históricas, eventos, CSV y rutas. Resultados ejecutados en docs/lab10/Verificacion.md. El ejecutable incluye --verify para repetir estos casos sin tocar la base del usuario.
