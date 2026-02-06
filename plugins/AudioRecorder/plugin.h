#ifndef AUDIORECORDER_PLUGIN_H
#define AUDIORECORDER_PLUGIN_H

#include <QQmlExtensionPlugin>

class AudioRecorderPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QQmlExtensionInterface")

public:
    void registerTypes(const char *uri);
};

#endif
