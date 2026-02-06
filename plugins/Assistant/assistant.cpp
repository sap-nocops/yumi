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

#include <cstring>
#include <vector>
#include <QDebug>
#include <QAudioDeviceInfo>
#include <QtEndian>
#include <QDataStream>

#include "common.h"
#include "assistant.h"

Assistant::Assistant() {
    struct whisper_context_params cparams = whisper_context_default_params();
    cparams.use_gpu = false;
    cparams.flash_attn = false;

    ctx = whisper_init_from_file_with_params("assets/ggml-tiny.en.bin", cparams);
    qDebug() << "whisper ctx initializing...........";
    if (!ctx) {
        qDebug() << "Assistant: failed to initialize whisper";
    }
    qDebug() << "whisper ctx initialized";
    wparams = whisper_full_default_params(WHISPER_SAMPLING_BEAM_SEARCH);

    wparams.print_progress = false;
    wparams.print_special = false;
    wparams.print_realtime = false;
    wparams.print_timestamps = false;
    wparams.translate = true;
    wparams.no_context = true;
    wparams.no_timestamps = true;
    wparams.single_segment = true;
    wparams.max_tokens = 32;
    wparams.language = "en";
    wparams.n_threads = 2;
    wparams.audio_ctx = 0;
    wparams.temperature = 0.4f;
    wparams.temperature_inc = 1.0f;
    wparams.greedy.best_of = 5;
    wparams.beam_search.beam_size = 5;
    //wparams.initial_prompt = "set an alarm for 8 am";
    //wparams.suppress_regex = params.suppress_regex.c_str();
/*
    const auto & grammar_parsed = params.grammar_parsed;
    auto grammar_rules = grammar_parsed.c_rules();

    if (!params.grammar_parsed.rules.empty() && !grammar_rule.empty()) {
        if (grammar_parsed.symbol_ids.find(grammar_rule) == grammar_parsed.symbol_ids.end()) {
            fprintf(stderr, "%s: warning: grammar rule '%s' not found - skipping grammar sampling\n", __func__, grammar_rule.c_str());
        } else {
            wparams.grammar_rules   = grammar_rules.data();
            wparams.n_grammar_rules = grammar_rules.size();
            wparams.i_start_rule    = grammar_parsed.symbol_ids.at(grammar_rule);
            wparams.grammar_penalty = params.grammar_penalty;
        }
    }*/
}

Assistant::~Assistant() {
    if (!ctx) {
        return;
    }
    whisper_print_timings(ctx);
    whisper_free(ctx);
}

qint64 Assistant::readData(char *data, qint64 maxlen)
{
    Q_UNUSED(data);
    Q_UNUSED(maxlen);

    return 0;
}

qint64 Assistant::writeData(const char *data, qint64 len) {
  	m_audioBuffer.append(data, len);
	//qDebug() << "Buffering...";
    // Check if the buffer has enough data for processing
    if (m_audioBuffer.size() >= m_requiredBufferSize) {
        processAudioBuffer();
    }

    return len;
}

void Assistant::processAudioBuffer() {
    if (!ctx) {
        qDebug() << "whisper not initialized";
        return;
    }

    const char *data = m_audioBuffer.constData();
    int len = m_audioBuffer.size();
    std::vector<float> floatData;
    floatData.resize(len / 2);
    int j = 0;
    for(int i = 0; i < len; i += 2) {
        uchar valueArray[2];
        valueArray[0] = (uchar)data[i];
        valueArray[1] = (uchar)data[i+1];
        qint16 value = getValueInt16(valueArray);

        // Normalize the value [-1 < x < 1]
        float valueFloat = 1.0 * value / getPeakValue();
        floatData[j] = valueFloat;
        j++;
    }
	m_audioBuffer.clear();
    if (!::vad_simple(floatData, WHISPER_SAMPLE_RATE, 1000, 0.6f, 100.0f, false)) {
        return;
    }

    qDebug() << "whisper_full";
    if (whisper_full(ctx, wparams, floatData.data(), floatData.size()) != 0) {
        qDebug() << "whisper_full failed";
        return;
    }
    qDebug() << "whisper_full END";

    QString result;
    const int n_segments = whisper_full_n_segments(ctx);
    qDebug() << "segments: " << n_segments;
    for (int i = 0; i < n_segments; ++i) {
        const char *text = whisper_full_get_segment_text(ctx, i);
        result += text;
    }
    qDebug() << "result: " << result;
    //TODO emit signal with result
}

qint16 Assistant::getValueInt16(const uchar *ptr)
{
    qint16 realValue = 0;
    if (m_format.sampleSize() == 8) {
        const qint16 value = *reinterpret_cast<const quint8*>(ptr);
        if (m_format.sampleType() == QAudioFormat::UnSignedInt) {
            realValue = value - getPeakValue() - 1;
        } else if (m_format.sampleType() == QAudioFormat::SignedInt) {
            realValue = value;
        }
    } else if (m_format.sampleSize() == 16) {
        qint16 value = 0;
        if (m_format.byteOrder() == QAudioFormat::LittleEndian) {
            value = qFromLittleEndian<quint16>(ptr);
        } else {
            value = qFromBigEndian<quint16>(ptr);
        }

        if (m_format.sampleType() == QAudioFormat::UnSignedInt) {
            realValue = value - getPeakValue();
        } else if (m_format.sampleType() == QAudioFormat::SignedInt) {
            realValue = value;
        }
    }
    return realValue;
}

double Assistant::getPeakValue()
{
    if (!m_format.isValid()) {
      	qDebug() << "Format not valid";
        return double(0);
	}

    if (m_format.codec() != "audio/pcm") {
        return double(0);
    }

    switch (m_format.sampleType()) {
    case QAudioFormat::Unknown:
        break;
    case QAudioFormat::Float:
        if (m_format.sampleSize() != 32)
            return double(0);
        return double(1.00003);
    case QAudioFormat::SignedInt:
        if (m_format.sampleSize() == 32)
            return double(INT_MAX);
        if (m_format.sampleSize() == 16)
            return double(SHRT_MAX);
        if (m_format.sampleSize() == 8)
            return double(CHAR_MAX);
        break;
    case QAudioFormat::UnSignedInt:
        if (m_format.sampleSize() == 32)
            return double(UINT_MAX);
        if (m_format.sampleSize() == 16)
            return double(USHRT_MAX);
        if (m_format.sampleSize() == 8)
            return double(UCHAR_MAX);
        break;
    }

    return double(0);
}

void Assistant::start() {
   qDebug() << "********* START *********";
    m_format.setSampleRate(48000);
    m_format.setCodec("audio/pcm");
    m_format.setSampleSize(16);
    m_format.setChannelCount(2);
    m_format.setByteOrder(QAudioFormat::LittleEndian);
    m_format.setSampleType(QAudioFormat::SignedInt);

    QAudioDeviceInfo info = QAudioDeviceInfo::defaultInputDevice();

    qDebug() << "deviceName: " << info.deviceName();
    qDebug() << "isFormatSupported: " << info.isFormatSupported(m_format);
    qDebug() << "isNull: " << info.isNull();
    qDebug() << "preferredFormat: " << info.preferredFormat();
    qDebug() << "codecs: " << info.supportedCodecs();
    qDebug() << "byte order: " << info.supportedByteOrders();
    qDebug() << "supportedChannelCounts: " << info.supportedChannelCounts();
    qDebug() << "supportedSampleRates: " << info.supportedSampleRates();
    qDebug() << "supportedSampleSizes: " << info.supportedSampleSizes();
    qDebug() << "supportedSampleTypes: " << info.supportedSampleTypes();

    if (!info.isFormatSupported(m_format)) {
        qWarning() << "Default format not supported - trying to use nearest";
        m_format = info.nearestFormat(m_format);
    }
    m_audioInput.reset(new QAudioInput(info, m_format));

    qDebug() << "m_formatsampleSize(): " << m_format.sampleSize();
    qDebug() << "m_format.sampleType(): " << m_format.sampleType();
    qDebug() << "m_format.codec(): " << m_format.codec();

    open(QIODevice::WriteOnly);
    m_audioInput->setVolume(1.0);
    m_audioInput->start(this);
    qDebug() << "******** STARTED ********";
}

void Assistant::stop() {
    qDebug() << "********* STOP  *********";
    close();
    m_audioInput->stop();
    m_audioInput.reset();
    qDebug() << "******** STOPPED ********";
}
