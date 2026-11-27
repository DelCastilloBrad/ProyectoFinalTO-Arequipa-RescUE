# Migración nativa para Laboratorio 10

## Specs
Autorización explícita del usuario (27/11/2026): migrar la aplicación completa a C++17/Qt, reorganizar include/src, usar un único .pro y README breve, preservar funciones y adaptar entregables. Fork autorizado: DelCastilloBrad/ProyectoFinalTO-Arequipa-RescUE; base d959b41. El cambio sustituye las restricciones de stack Java únicamente para esta rama de entrega. Se conserva el original en main y en el historial Git.

La aplicación final no iniciará Java, Maven, Spring ni WebEngine. Usará Qt Widgets, un servicio C++, grafo genérico C++ y repositorio transaccional local SQLite (base separada). No se migrará ni borrará la base MySQL anterior. Es una sustitución de persistencia documentada; no se afirmará compatibilidad de los archivos SQLite con las tablas del backend Java.

Paridad funcional: catálogos, 7 estados de emergencia, equipamiento y preservación, Dijkstra N01-N10, 2 colas, reservas/entrega/alta, reglas versionadas, simulación discreta, reloj persistente, trazabilidad, métricas y CSV. Las verificaciones internas no son un entregable adicional impuesto por la guía.

## Tasks
- [x] Crear fork y comprobar base más reciente.
- [x] Dominio C++, repositorio transaccional y servicio de casos de uso.
- [x] Interfaz Qt Widgets con todas las funciones operativas.
- [x] Compilar .pro y verificar casos críticos y demostración.
- [x] Revisiones independientes sobre snapshot inmutable conforme a AGENTS.
- [x] Informe, cuestionario, seis diapositivas y guion coherentes con la implementación nativa.
- [x] Publicar rama y verificar que el árbol remoto coincide con el local.
- [x] Generar el paquete de entrega y validar su estructura.

## Log
Base d959b41 solo añade documentación respecto de f6eaf25; las reglas Java usadas como referencia siguen iguales. La versión híbrida anterior se conserva en su rama local. Engram/ODD global no están disponibles; se registra el contexto aquí.
Risk: item 5 (cambio de plataforma, persistencia aislada y entrega).

Verificación ejecutada: 18 casos críticos aprobados, flujo UI aprobado y diez vistas capturadas. Revisiones a ciegas sobre a53b954 y c17bbad; hallazgos reproducidos y corregidos con casos específicos. Se conserva un límite de dos rondas y no se atribuye a los jueces la revisión del fix posterior. No se trasladan cifras históricas Java a esta entrega.

Rama publicada y verificada: entrega/lab10-cpp del fork DelCastilloBrad/ProyectoFinalTO-Arequipa-RescUE. PDFs y PPTX finales en entrega/. No se modificó main del repositorio original.

Paquete: ARE_Lab10_Cpp_Entrega.zip; incluye un único .pro, código nativo, README y entregables PDF/PPTX. Se valida CRC y compilación adicional desde la copia extraída en una ruta con espacios. El almacenamiento final del paquete se realiza al cerrar la entrega.

Corrección visual posterior: el popup de QComboBox heredaba el fondo oscuro del sistema y mantenía texto azul oscuro. Se fijan fondo, texto y selección del QAbstractItemView. Verificado visualmente con paleta oscura Fusion y recompilación del ejecutable; las reglas operativas no cambian.
