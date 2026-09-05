QT += core gui widgets network

TARGET   = QtScanner
TEMPLATE = app

CONFIG  += c++17

SOURCES += \
    main.cpp \
    MainWindow.cpp \
    ScannerEngine.cpp \
    FrequencyList.cpp \
    FrequencyEditor.cpp

HEADERS += \
    MainWindow.h \
    ScannerEngine.h \
    FrequencyList.h \
    FrequencyEditor.h
