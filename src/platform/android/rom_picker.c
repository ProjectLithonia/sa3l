/* The Storage Access Framework file picker, through SA3Activity.pickRomFile(). */
#include <stdio.h>

#include <SDL.h>

#include "global.h"
#include "platform/shared/platform_paths.h"

#include <jni.h>

bool32 Platform_PickRomFile(char *outBuf, size_t outSize)
{
    JNIEnv *env;
    jobject activity;
    jclass cls;
    jmethodID mid;
    jstring jpath;
    const char *cpath;

    if (outBuf == NULL || outSize < 2) {
        return FALSE;
    }
    outBuf[0] = '\0';

    env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    if (env == NULL) {
        return FALSE;
    }
    activity = (jobject)SDL_AndroidGetActivity();
    if (activity == NULL) {
        return FALSE;
    }
    cls = (*env)->GetObjectClass(env, activity);
    if (cls == NULL) {
        (*env)->DeleteLocalRef(env, activity);
        return FALSE;
    }
    mid = (*env)->GetMethodID(env, cls, "pickRomFile", "()Ljava/lang/String;");
    if (mid == NULL) {
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        }
        (*env)->DeleteLocalRef(env, cls);
        (*env)->DeleteLocalRef(env, activity);
        return FALSE;
    }
    jpath = (jstring)(*env)->CallObjectMethod(env, activity, mid);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        jpath = NULL;
    }
    if (jpath != NULL) {
        cpath = (*env)->GetStringUTFChars(env, jpath, NULL);
        if (cpath != NULL) {
            snprintf(outBuf, outSize, "%s", cpath);
            (*env)->ReleaseStringUTFChars(env, jpath, cpath);
        }
        (*env)->DeleteLocalRef(env, jpath);
    }
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, activity);
    return (outBuf[0] != '\0') ? TRUE : FALSE;
}
