#include <QtQml>
#include <QtQml/QQmlContext>

#include "plugin.h"
#include "audiorecorder.h"

void AudioRecorderPlugin::registerTypes(const char *uri) {
    //@uri AudioRecorder
    qmlRegisterType<AudioRecorder>(uri, 1, 0, "AudioRecorder");
}
