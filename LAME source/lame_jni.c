/* Connects Lame.kt to libmp3lame.so. LAME itself stays a separate, unmodified library. */
#include <jni.h>
#include <stdlib.h>
#include "lame.h"

typedef struct { lame_global_flags *lame; int channels; } encoder;

JNIEXPORT jlong JNICALL Java_com_latheefshaik_videocompressor_Lame_open(JNIEnv *env, jclass c, jint rate, jint outRate, jint channels, jint kbps) {
    encoder *e = calloc(1, sizeof(encoder));
    if (!e) return 0;
    e->channels = channels;
    e->lame = lame_init();
    if (e->lame) {
        lame_set_in_samplerate(e->lame, rate);
        lame_set_out_samplerate(e->lame, outRate);
        lame_set_num_channels(e->lame, channels);
        lame_set_mode(e->lame, channels == 1 ? MONO : JOINT_STEREO);
        lame_set_VBR(e->lame, vbr_off);
        lame_set_brate(e->lame, kbps);
        /* The first frame holds the exact length. Lame.kt fills it in at the end. */
        lame_set_bWriteVbrTag(e->lame, 1);
        lame_set_write_id3tag_automatic(e->lame, 0);
        if (lame_init_params(e->lame) >= 0) return (jlong) (intptr_t) e;
        lame_close(e->lame);
    }
    free(e);
    return 0;
}

/* pcm holds interleaved 16-bit samples. Returns the number of bytes written to out, or a negative error. */
JNIEXPORT jint JNICALL Java_com_latheefshaik_videocompressor_Lame_encode(JNIEnv *env, jclass c, jlong h, jshortArray pcm, jint frames, jbyteArray out) {
    encoder *e = (encoder *) (intptr_t) h;
    if (frames < 0 || (jlong) frames * e->channels > (*env)->GetArrayLength(env, pcm)) return -100;
    jshort *in = (*env)->GetShortArrayElements(env, pcm, NULL);
    if (!in) return -100;
    jbyte *to = (*env)->GetByteArrayElements(env, out, NULL);
    if (!to) { (*env)->ReleaseShortArrayElements(env, pcm, in, JNI_ABORT); return -100; }
    jsize room = (*env)->GetArrayLength(env, out);
    int n = e->channels == 1
        ? lame_encode_buffer(e->lame, in, in, frames, (unsigned char *) to, room)
        : lame_encode_buffer_interleaved(e->lame, in, frames, (unsigned char *) to, room);
    (*env)->ReleaseByteArrayElements(env, out, to, 0);
    (*env)->ReleaseShortArrayElements(env, pcm, in, JNI_ABORT);
    return n;
}

JNIEXPORT jint JNICALL Java_com_latheefshaik_videocompressor_Lame_flush(JNIEnv *env, jclass c, jlong h, jbyteArray out) {
    encoder *e = (encoder *) (intptr_t) h;
    jbyte *to = (*env)->GetByteArrayElements(env, out, NULL);
    if (!to) return -100;
    int n = lame_encode_flush(e->lame, (unsigned char *) to, (*env)->GetArrayLength(env, out));
    (*env)->ReleaseByteArrayElements(env, out, to, 0);
    return n;
}

/* The finished first frame. Call after flush. */
JNIEXPORT jint JNICALL Java_com_latheefshaik_videocompressor_Lame_tag(JNIEnv *env, jclass c, jlong h, jbyteArray out) {
    encoder *e = (encoder *) (intptr_t) h;
    jbyte *to = (*env)->GetByteArrayElements(env, out, NULL);
    if (!to) return -100;
    int n = (int) lame_get_lametag_frame(e->lame, (unsigned char *) to, (size_t) (*env)->GetArrayLength(env, out));
    (*env)->ReleaseByteArrayElements(env, out, to, 0);
    return n;
}

JNIEXPORT void JNICALL Java_com_latheefshaik_videocompressor_Lame_close(JNIEnv *env, jclass c, jlong h) {
    encoder *e = (encoder *) (intptr_t) h;
    lame_close(e->lame);
    free(e);
}
