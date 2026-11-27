QT += core gui widgets sql
CONFIG += c++17 warn_on
TEMPLATE = app
TARGET = ARE
INCLUDEPATH += $$PWD/include
SOURCES += src/main.cpp \
    src/domain/Domain.cpp \
    src/domain/Serialization.cpp \
    src/domain/Reporting.cpp \
    src/infrastructure/SqliteRepository.cpp \
    src/application/Service.cpp \
    src/application/Verification.cpp \
    src/presentation/Controller.cpp \
    src/presentation/TableModel.cpp \
    src/presentation/MainWindow.cpp
HEADERS += include/domain/Domain.h \
    include/domain/WeightedGraph.h \
    include/application/Repository.h \
    include/application/Service.h \
    include/application/Verification.h \
    include/infrastructure/SqliteRepository.h \
    include/presentation/Controller.h \
    include/presentation/TableModel.h \
    include/presentation/MainWindow.h
RESOURCES += resources/are.qrc
unix:!macx: LIBS += -lpthread
