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

#include <QDebug>
#include <QAudioFormat>
#include <QAudioDeviceInfo>
#include <QBuffer>
#include <QUrl>
#include <vector>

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
}

Assistant::~Assistant() {
    if (!ctx) {
        return;
    }
    whisper_print_timings(ctx);
    whisper_free(ctx);
}

QString Assistant::transcribe() {
    qDebug() << "Transcribing audio";
    if (!ctx) {
        qDebug() << "whisper not initialized";
        return "";
    }
    whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_BEAM_SEARCH);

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
    qDebug() << "audio to float";
    std::vector<float> pcmf32;
    const int16_t *data = reinterpret_cast<const int16_t *>(m_audioData.constData());
    int numSamples = m_audioData.size() / sizeof(int16_t);
    qDebug() << "numSamples: " << numSamples;
    pcmf32.reserve(numSamples);

    for (int i = 0; i < numSamples; ++i) {
        pcmf32.push_back(static_cast<float>(data[i]) / 32768.0f); // Normalizza il valore
    }
    qDebug() << "whisper_full";
    if (whisper_full(ctx, wparams, pcmf32.data(), pcmf32.size()) != 0) {
        qDebug() << "whisper_full failed";
        return "";
    }

    QString result;

    const int n_segments = whisper_full_n_segments(ctx);
    qDebug() << "segments: " << n_segments;
    for (int i = 0; i < n_segments; ++i) {
        const char *text = whisper_full_get_segment_text(ctx, i);

        result += text;
    }
    qDebug() << "result: " << result;
    return result;
}

void Assistant::start() {
    qDebug() << "Start";
    QAudioFormat inputFormat;
    inputFormat.setSampleRate(8000);
    inputFormat.setCodec("audio/pcm");
    inputFormat.setSampleSize(16);
    inputFormat.setChannelCount(1);
    inputFormat.setByteOrder(QAudioFormat::LittleEndian);
    inputFormat.setSampleType(QAudioFormat::SignedInt);
    qDebug() << "QAudioFormat";

    QAudioDeviceInfo info = QAudioDeviceInfo::defaultInputDevice();
    qDebug() << "QAudioDeviceInfo";

    m_audioInput = new QAudioInput(info, inputFormat, this);
    qDebug() << "QAudioInput";

    QBuffer buffer(&m_audioData);
    buffer.open(QIODevice::ReadWrite);
    qDebug() << "QBuffer";

    m_audioInput->start(&buffer);
    qDebug() << "m_audioInput->start()";
}

void Assistant::stop() {
    m_audioInput->stop();
    delete m_audioInput;
}