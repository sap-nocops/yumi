/*
 * Copyright (C) 2024  Lorenzo Torracchi
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * yumi is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ASSISTANT_H
#define ASSISTANT_H

#include <QObject>
#include <QAudioInput>
#include <QScopedPointer>
#include <QAudioFormat>
#include <QByteArray>

#include "whisper.h"

class Assistant: public QIODevice {
    Q_OBJECT

public:
    Assistant();
    ~Assistant();

    qint64 readData(char *data, qint64 maxlen) override;
    qint64 writeData(const char *data, qint64 len) override;
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
private:
    void processAudioBuffer();
    qint16 getValueInt16(const uchar *ptr);
    double getPeakValue();

private:
    QScopedPointer<QAudioInput> m_audioInput;
    QAudioFormat m_format;
    struct whisper_context* ctx;
    whisper_full_params wparams;
    QByteArray m_audioBuffer;
    const qint64 m_requiredBufferSize = 96000; // Example: 2 second of 16-bit mono audio at 48 kH
};

#endif
