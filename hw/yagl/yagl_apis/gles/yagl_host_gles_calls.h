/*
 * yagl
 *
 * Copyright (c) 2000 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#ifndef _QEMU_YAGL_HOST_GLES_CALLS_H
#define _QEMU_YAGL_HOST_GLES_CALLS_H

#include "yagl_api.h"
#include "yagl_inc/GL/gl.h"

struct yagl_api_ps *yagl_host_gles_process_init(struct yagl_process_state *ps, struct yagl_api *api);

void yagl_host_glDrawArrays(struct yagl_thread_state *cur_ts,
    GLenum mode,
    GLint first,
    GLsizei count);
void yagl_host_glDrawElements(struct yagl_thread_state *cur_ts,
    GLenum mode,
    GLsizei count,
    GLenum type,
    const GLvoid *indices, int32_t indices_count);
void yagl_host_glReadPixelsData(struct yagl_thread_state *cur_ts,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height,
    GLenum format,
    GLenum type,
    GLvoid *pixels, int32_t pixels_maxcount, int32_t *pixels_count);
void yagl_host_glReadPixelsOffset(struct yagl_thread_state *cur_ts,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height,
    GLenum format,
    GLenum type,
    uintptr_t pixels);
void yagl_host_glDrawArraysInstanced(struct yagl_thread_state *cur_ts,
    GLenum mode,
    GLint start,
    GLsizei count,
    GLsizei primcount);
void yagl_host_glDrawElementsInstanced(struct yagl_thread_state *cur_ts,
    GLenum mode,
    GLsizei count,
    GLenum type,
    const void *indices, int32_t indices_count,
    GLsizei primcount);
void yagl_host_glDrawRangeElements(struct yagl_thread_state *cur_ts,
    GLenum mode,
    GLuint start,
    GLuint end,
    GLsizei count,
    GLenum type,
    const GLvoid *indices, int32_t indices_count);
void yagl_host_glGenVertexArrays(struct yagl_thread_state *cur_ts,
    const GLuint *arrays, int32_t arrays_count);
void yagl_host_glBindVertexArray(struct yagl_thread_state *cur_ts,
    GLuint array);
void yagl_host_glDisableVertexAttribArray(struct yagl_thread_state *cur_ts,
    GLuint index);
void yagl_host_glEnableVertexAttribArray(struct yagl_thread_state *cur_ts,
    GLuint index);
void yagl_host_glVertexAttribPointerData(struct yagl_thread_state *cur_ts,
    GLuint indx,
    GLint size,
    GLenum type,
    GLboolean normalized,
    GLsizei stride,
    GLint first,
    const GLvoid *data, int32_t data_count);
void yagl_host_glVertexAttribPointerOffset(struct yagl_thread_state *cur_ts,
    GLuint indx,
    GLint size,
    GLenum type,
    GLboolean normalized,
    GLsizei stride,
    uintptr_t offset);
void yagl_host_glVertexPointerData(struct yagl_thread_state *cur_ts,
    GLint size,
    GLenum type,
    GLsizei stride,
    GLint first,
    const GLvoid *data, int32_t data_count);
void yagl_host_glVertexPointerOffset(struct yagl_thread_state *cur_ts,
    GLint size,
    GLenum type,
    GLsizei stride,
    uintptr_t offset);
void yagl_host_glNormalPointerData(struct yagl_thread_state *cur_ts,
    GLenum type,
    GLsizei stride,
    GLint first,
    const GLvoid *data, int32_t data_count);
void yagl_host_glNormalPointerOffset(struct yagl_thread_state *cur_ts,
    GLenum type,
    GLsizei stride,
    uintptr_t offset);
void yagl_host_glColorPointerData(struct yagl_thread_state *cur_ts,
    GLint size,
    GLenum type,
    GLsizei stride,
    GLint first,
    const GLvoid *data, int32_t data_count);
void yagl_host_glColorPointerOffset(struct yagl_thread_state *cur_ts,
    GLint size,
    GLenum type,
    GLsizei stride,
    uintptr_t offset);
void yagl_host_glTexCoordPointerData(struct yagl_thread_state *cur_ts,
    GLint tex_id,
    GLint size,
    GLenum type,
    GLsizei stride,
    GLint first,
    const GLvoid *data, int32_t data_count);
void yagl_host_glTexCoordPointerOffset(struct yagl_thread_state *cur_ts,
    GLint size,
    GLenum type,
    GLsizei stride,
    uintptr_t offset);
void yagl_host_glDisableClientState(struct yagl_thread_state *cur_ts,
    GLenum array);
void yagl_host_glEnableClientState(struct yagl_thread_state *cur_ts,
    GLenum array);
void yagl_host_glVertexAttribDivisor(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLuint divisor);
void yagl_host_glVertexAttribIPointerData(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLint size,
    GLenum type,
    GLsizei stride,
    GLint first,
    const GLvoid *data, int32_t data_count);
void yagl_host_glVertexAttribIPointerOffset(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLint size,
    GLenum type,
    GLsizei stride,
    uintptr_t offset);
void yagl_host_glGenBuffers(struct yagl_thread_state *cur_ts,
    const GLuint *buffers, int32_t buffers_count);
void yagl_host_glBindBuffer(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint buffer);
void yagl_host_glBufferData(struct yagl_thread_state *cur_ts,
    GLenum target,
    const GLvoid *data, int32_t data_count,
    GLenum usage);
void yagl_host_glBufferSubData(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLsizei offset,
    const GLvoid *data, int32_t data_count);
void yagl_host_glBindBufferBase(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint index,
    GLuint buffer);
void yagl_host_glBindBufferRange(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint index,
    GLuint buffer,
    GLint offset,
    GLsizei size);
void yagl_host_glMapBuffer(struct yagl_thread_state *cur_ts,
    GLuint buffer,
    const GLuint *ranges, int32_t ranges_count,
    GLvoid *data, int32_t data_maxcount, int32_t *data_count);
void yagl_host_glCopyBufferSubData(struct yagl_thread_state *cur_ts,
    GLenum readTarget,
    GLenum writeTarget,
    GLintptr readOffset,
    GLintptr writeOffset,
    GLsizei size);
void yagl_host_glGenTextures(struct yagl_thread_state *cur_ts,
    const GLuint *textures, int32_t textures_count);
void yagl_host_glBindTexture(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint texture);
void yagl_host_glActiveTexture(struct yagl_thread_state *cur_ts,
    GLenum texture);
void yagl_host_glCopyTexImage2D(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLenum internalformat,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height,
    GLint border);
void yagl_host_glCopyTexSubImage2D(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height);
void yagl_host_glGetTexParameterfv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLfloat *param);
void yagl_host_glGetTexParameteriv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLint *param);
void yagl_host_glTexImage2DData(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint internalformat,
    GLsizei width,
    GLsizei height,
    GLint border,
    GLenum format,
    GLenum type,
    const GLvoid *pixels, int32_t pixels_count);
void yagl_host_glTexImage2DOffset(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint internalformat,
    GLsizei width,
    GLsizei height,
    GLint border,
    GLenum format,
    GLenum type,
    uintptr_t pixels);
void yagl_host_glTexParameterf(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLfloat param);
void yagl_host_glTexParameterfv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glTexParameteri(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLint param);
void yagl_host_glTexParameteriv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    const GLint *params, int32_t params_count);
void yagl_host_glTexSubImage2DData(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLsizei width,
    GLsizei height,
    GLenum format,
    GLenum type,
    const GLvoid *pixels, int32_t pixels_count);
void yagl_host_glTexSubImage2DOffset(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLsizei width,
    GLsizei height,
    GLenum format,
    GLenum type,
    uintptr_t pixels);
void yagl_host_glClientActiveTexture(struct yagl_thread_state *cur_ts,
    GLenum texture);
void yagl_host_glTexEnvi(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLint param);
void yagl_host_glTexEnvf(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLfloat param);
void yagl_host_glMultiTexCoord4f(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLfloat s,
    GLfloat tt,
    GLfloat r,
    GLfloat q);
void yagl_host_glTexEnviv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    const GLint *params, int32_t params_count);
void yagl_host_glTexEnvfv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glGetTexEnviv(struct yagl_thread_state *cur_ts,
    GLenum env,
    GLenum pname,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetTexEnvfv(struct yagl_thread_state *cur_ts,
    GLenum env,
    GLenum pname,
    GLfloat *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glTexImage3DData(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint internalformat,
    GLsizei width,
    GLsizei height,
    GLsizei depth,
    GLint border,
    GLenum format,
    GLenum type,
    const void *pixels, int32_t pixels_count);
void yagl_host_glTexImage3DOffset(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint internalformat,
    GLsizei width,
    GLsizei height,
    GLsizei depth,
    GLint border,
    GLenum format,
    GLenum type,
    uintptr_t pixels);
void yagl_host_glTexSubImage3DData(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLint zoffset,
    GLsizei width,
    GLsizei height,
    GLsizei depth,
    GLenum format,
    GLenum type,
    const void *pixels, int32_t pixels_count);
void yagl_host_glTexSubImage3DOffset(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLint zoffset,
    GLsizei width,
    GLsizei height,
    GLsizei depth,
    GLenum format,
    GLenum type,
    uintptr_t pixels);
void yagl_host_glCopyTexSubImage3D(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLint zoffset,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height);
void yagl_host_glGenFramebuffers(struct yagl_thread_state *cur_ts,
    const GLuint *framebuffers, int32_t framebuffers_count);
void yagl_host_glBindFramebuffer(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint framebuffer);
void yagl_host_glFramebufferTexture2D(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum attachment,
    GLenum textarget,
    GLuint texture,
    GLint level);
void yagl_host_glFramebufferRenderbuffer(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum attachment,
    GLenum renderbuffertarget,
    GLuint renderbuffer);
void yagl_host_glBlitFramebuffer(struct yagl_thread_state *cur_ts,
    GLint srcX0,
    GLint srcY0,
    GLint srcX1,
    GLint srcY1,
    GLint dstX0,
    GLint dstY0,
    GLint dstX1,
    GLint dstY1,
    GLbitfield mask,
    GLenum filter);
void yagl_host_glDrawBuffers(struct yagl_thread_state *cur_ts,
    const GLenum *bufs, int32_t bufs_count);
void yagl_host_glReadBuffer(struct yagl_thread_state *cur_ts,
    GLenum mode);
void yagl_host_glFramebufferTexture3D(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum attachment,
    GLenum textarget,
    GLuint texture,
    GLint level,
    GLint zoffset);
void yagl_host_glFramebufferTextureLayer(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum attachment,
    GLuint texture,
    GLint level,
    GLint layer);
void yagl_host_glClearBufferiv(struct yagl_thread_state *cur_ts,
    GLenum buffer,
    GLint drawbuffer,
    const GLint *value, int32_t value_count);
void yagl_host_glClearBufferuiv(struct yagl_thread_state *cur_ts,
    GLenum buffer,
    GLint drawbuffer,
    const GLuint *value, int32_t value_count);
void yagl_host_glClearBufferfi(struct yagl_thread_state *cur_ts,
    GLenum buffer,
    GLint drawbuffer,
    GLfloat depth,
    GLint stencil);
void yagl_host_glClearBufferfv(struct yagl_thread_state *cur_ts,
    GLenum buffer,
    GLint drawbuffer,
    const GLfloat *value, int32_t value_count);
void yagl_host_glGenRenderbuffers(struct yagl_thread_state *cur_ts,
    const GLuint *renderbuffers, int32_t renderbuffers_count);
void yagl_host_glBindRenderbuffer(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint renderbuffer);
void yagl_host_glRenderbufferStorage(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum internalformat,
    GLsizei width,
    GLsizei height);
void yagl_host_glGetRenderbufferParameteriv(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum pname,
    GLint *param);
void yagl_host_glRenderbufferStorageMultisample(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLsizei samples,
    GLenum internalformat,
    GLsizei width,
    GLsizei height);
void yagl_host_glCreateProgram(struct yagl_thread_state *cur_ts,
    GLuint program);
void yagl_host_glCreateShader(struct yagl_thread_state *cur_ts,
    GLuint shader,
    GLenum type);
void yagl_host_glShaderSource(struct yagl_thread_state *cur_ts,
    GLuint shader,
    const GLchar *string, int32_t string_count);
void yagl_host_glAttachShader(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint shader);
void yagl_host_glDetachShader(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint shader);
void yagl_host_glCompileShader(struct yagl_thread_state *cur_ts,
    GLuint shader);
void yagl_host_glBindAttribLocation(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint index,
    const GLchar *name, int32_t name_count);
void yagl_host_glGetActiveAttrib(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint index,
    GLint *size,
    GLenum *type,
    GLchar *name, int32_t name_maxcount, int32_t *name_count);
void yagl_host_glGetActiveUniform(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint index,
    GLint *size,
    GLenum *type,
    GLchar *name, int32_t name_maxcount, int32_t *name_count);
int yagl_host_glGetAttribLocation(struct yagl_thread_state *cur_ts,
    GLuint program,
    const GLchar *name, int32_t name_count);
void yagl_host_glGetProgramiv(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLenum pname,
    GLint *param);
GLboolean yagl_host_glGetProgramInfoLog(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLchar *infolog, int32_t infolog_maxcount, int32_t *infolog_count);
void yagl_host_glGetShaderiv(struct yagl_thread_state *cur_ts,
    GLuint shader,
    GLenum pname,
    GLint *param);
GLboolean yagl_host_glGetShaderInfoLog(struct yagl_thread_state *cur_ts,
    GLuint shader,
    GLchar *infolog, int32_t infolog_maxcount, int32_t *infolog_count);
void yagl_host_glGetUniformfv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    GLuint program,
    uint32_t location,
    GLfloat *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetUniformiv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    GLuint program,
    uint32_t location,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
int yagl_host_glGetUniformLocation(struct yagl_thread_state *cur_ts,
    GLuint program,
    const GLchar *name, int32_t name_count);
void yagl_host_glGetVertexAttribfv(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLenum pname,
    GLfloat *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetVertexAttribiv(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLenum pname,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glLinkProgram(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glUniform1f(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLfloat x);
void yagl_host_glUniform1fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLfloat *v, int32_t v_count);
void yagl_host_glUniform1i(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLint x);
void yagl_host_glUniform1iv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLint *v, int32_t v_count);
void yagl_host_glUniform2f(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLfloat x,
    GLfloat y);
void yagl_host_glUniform2fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLfloat *v, int32_t v_count);
void yagl_host_glUniform2i(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLint x,
    GLint y);
void yagl_host_glUniform2iv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLint *v, int32_t v_count);
void yagl_host_glUniform3f(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLfloat x,
    GLfloat y,
    GLfloat z);
void yagl_host_glUniform3fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLfloat *v, int32_t v_count);
void yagl_host_glUniform3i(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLint x,
    GLint y,
    GLint z);
void yagl_host_glUniform3iv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLint *v, int32_t v_count);
void yagl_host_glUniform4f(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLfloat x,
    GLfloat y,
    GLfloat z,
    GLfloat w);
void yagl_host_glUniform4fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLfloat *v, int32_t v_count);
void yagl_host_glUniform4i(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLint x,
    GLint y,
    GLint z,
    GLint w);
void yagl_host_glUniform4iv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLint *v, int32_t v_count);
void yagl_host_glUniformMatrix2fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix3fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix4fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUseProgram(struct yagl_thread_state *cur_ts,
    GLuint program);
void yagl_host_glValidateProgram(struct yagl_thread_state *cur_ts,
    GLuint program);
void yagl_host_glVertexAttrib1f(struct yagl_thread_state *cur_ts,
    GLuint indx,
    GLfloat x);
void yagl_host_glVertexAttrib1fv(struct yagl_thread_state *cur_ts,
    GLuint indx,
    const GLfloat *values, int32_t values_count);
void yagl_host_glVertexAttrib2f(struct yagl_thread_state *cur_ts,
    GLuint indx,
    GLfloat x,
    GLfloat y);
void yagl_host_glVertexAttrib2fv(struct yagl_thread_state *cur_ts,
    GLuint indx,
    const GLfloat *values, int32_t values_count);
void yagl_host_glVertexAttrib3f(struct yagl_thread_state *cur_ts,
    GLuint indx,
    GLfloat x,
    GLfloat y,
    GLfloat z);
void yagl_host_glVertexAttrib3fv(struct yagl_thread_state *cur_ts,
    GLuint indx,
    const GLfloat *values, int32_t values_count);
void yagl_host_glVertexAttrib4f(struct yagl_thread_state *cur_ts,
    GLuint indx,
    GLfloat x,
    GLfloat y,
    GLfloat z,
    GLfloat w);
void yagl_host_glVertexAttrib4fv(struct yagl_thread_state *cur_ts,
    GLuint indx,
    const GLfloat *values, int32_t values_count);
void yagl_host_glGetActiveUniformsiv(struct yagl_thread_state *cur_ts,
    GLuint program,
    const GLuint *uniformIndices, int32_t uniformIndices_count,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetUniformIndices(struct yagl_thread_state *cur_ts,
    GLuint program,
    const GLchar *uniformNames, int32_t uniformNames_count,
    GLuint *uniformIndices, int32_t uniformIndices_maxcount, int32_t *uniformIndices_count);
GLuint yagl_host_glGetUniformBlockIndex(struct yagl_thread_state *cur_ts,
    GLuint program,
    const GLchar *uniformBlockName, int32_t uniformBlockName_count);
void yagl_host_glUniformBlockBinding(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint uniformBlockIndex,
    GLuint uniformBlockBinding);
void yagl_host_glGetActiveUniformBlockName(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint uniformBlockIndex,
    GLchar *uniformBlockName, int32_t uniformBlockName_maxcount, int32_t *uniformBlockName_count);
void yagl_host_glGetActiveUniformBlockiv(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLuint uniformBlockIndex,
    GLenum pname,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetVertexAttribIiv(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLenum pname,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetVertexAttribIuiv(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLenum pname,
    GLuint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glVertexAttribI4i(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLint x,
    GLint y,
    GLint z,
    GLint w);
void yagl_host_glVertexAttribI4ui(struct yagl_thread_state *cur_ts,
    GLuint index,
    GLuint x,
    GLuint y,
    GLuint z,
    GLuint w);
void yagl_host_glVertexAttribI4iv(struct yagl_thread_state *cur_ts,
    GLuint index,
    const GLint *v, int32_t v_count);
void yagl_host_glVertexAttribI4uiv(struct yagl_thread_state *cur_ts,
    GLuint index,
    const GLuint *v, int32_t v_count);
void yagl_host_glGetUniformuiv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    GLuint program,
    uint32_t location,
    GLuint *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glUniform1ui(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLuint v0);
void yagl_host_glUniform2ui(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLuint v0,
    GLuint v1);
void yagl_host_glUniform3ui(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLuint v0,
    GLuint v1,
    GLuint v2);
void yagl_host_glUniform4ui(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLuint v0,
    GLuint v1,
    GLuint v2,
    GLuint v3);
void yagl_host_glUniform1uiv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLuint *v, int32_t v_count);
void yagl_host_glUniform2uiv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLuint *v, int32_t v_count);
void yagl_host_glUniform3uiv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLuint *v, int32_t v_count);
void yagl_host_glUniform4uiv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    const GLuint *v, int32_t v_count);
void yagl_host_glUniformMatrix2x3fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix2x4fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix3x2fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix3x4fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix4x2fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glUniformMatrix4x3fv(struct yagl_thread_state *cur_ts,
    GLboolean tl,
    uint32_t location,
    GLboolean transpose,
    const GLfloat *value, int32_t value_count);
void yagl_host_glGetIntegerv(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLint *params, int32_t params_maxcount, int32_t *params_count);
int yagl_host_glGetFragDataLocation(struct yagl_thread_state *cur_ts,
    GLuint program,
    const GLchar *name, int32_t name_count);
void yagl_host_glGetFloatv(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLfloat *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glGetString(struct yagl_thread_state *cur_ts,
    GLenum name,
    GLchar *str, int32_t str_maxcount, int32_t *str_count);
GLboolean yagl_host_glIsEnabled(struct yagl_thread_state *cur_ts, GLenum cap);
void yagl_host_glGenTransformFeedbacks(struct yagl_thread_state *cur_ts,
    const GLuint *ids, int32_t ids_count);
void yagl_host_glBindTransformFeedback(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint id);
void yagl_host_glBeginTransformFeedback(struct yagl_thread_state *cur_ts,
    GLenum primitiveMode);
void yagl_host_glEndTransformFeedback(struct yagl_thread_state *cur_ts);
void yagl_host_glPauseTransformFeedback(struct yagl_thread_state *cur_ts);
void yagl_host_glResumeTransformFeedback(struct yagl_thread_state *cur_ts);
void yagl_host_glTransformFeedbackVaryings(struct yagl_thread_state *cur_ts,
    struct yagl_transport *t,
    GLuint program,
    const GLchar *varyings, int32_t varyings_count,
    GLenum bufferMode);
void yagl_host_glGetTransformFeedbackVaryings(struct yagl_thread_state *cur_ts,
    GLuint program,
    GLsizei *sizes, int32_t sizes_maxcount, int32_t *sizes_count,
    GLenum *types, int32_t types_maxcount, int32_t *types_count);
void yagl_host_glGenQueries(struct yagl_thread_state *cur_ts,
    const GLuint *ids, int32_t ids_count);
void yagl_host_glBeginQuery(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint id);
void yagl_host_glEndQuery(struct yagl_thread_state *cur_ts,
    GLenum target);
GLboolean yagl_host_glGetQueryObjectuiv(struct yagl_thread_state *cur_ts,
    GLuint id,
    GLenum pname, GLuint *result);
void yagl_host_glGenSamplers(struct yagl_thread_state *cur_ts,
    const GLuint *samplers, int32_t samplers_count);
void yagl_host_glBindSampler(struct yagl_thread_state *cur_ts,
    GLuint unit,
    GLuint sampler);
void yagl_host_glSamplerParameteri(struct yagl_thread_state *cur_ts,
    GLuint sampler,
    GLenum pname,
    GLint param);
void yagl_host_glSamplerParameteriv(struct yagl_thread_state *cur_ts,
    GLuint sampler,
    GLenum pname,
    const GLint *param, int32_t param_count);
void yagl_host_glSamplerParameterf(struct yagl_thread_state *cur_ts,
    GLuint sampler,
    GLenum pname,
    GLfloat param);
void yagl_host_glSamplerParameterfv(struct yagl_thread_state *cur_ts,
    GLuint sampler,
    GLenum pname,
    const GLfloat *param, int32_t param_count);
void yagl_host_glDeleteObjects(struct yagl_thread_state *cur_ts,
    const GLuint *objects, int32_t objects_count);
void yagl_host_glBlendEquation(struct yagl_thread_state *cur_ts,
    GLenum mode);
void yagl_host_glBlendEquationSeparate(struct yagl_thread_state *cur_ts,
    GLenum modeRGB,
    GLenum modeAlpha);
void yagl_host_glBlendFunc(struct yagl_thread_state *cur_ts,
    GLenum sfactor,
    GLenum dfactor);
void yagl_host_glBlendFuncSeparate(struct yagl_thread_state *cur_ts,
    GLenum srcRGB,
    GLenum dstRGB,
    GLenum srcAlpha,
    GLenum dstAlpha);
void yagl_host_glBlendColor(struct yagl_thread_state *cur_ts,
    GLclampf red,
    GLclampf green,
    GLclampf blue,
    GLclampf alpha);
void yagl_host_glClear(struct yagl_thread_state *cur_ts,
    GLbitfield mask);
void yagl_host_glClearColor(struct yagl_thread_state *cur_ts,
    GLclampf red,
    GLclampf green,
    GLclampf blue,
    GLclampf alpha);
void yagl_host_glClearDepthf(struct yagl_thread_state *cur_ts,
    GLclampf depth);
void yagl_host_glClearStencil(struct yagl_thread_state *cur_ts,
    GLint s);
void yagl_host_glColorMask(struct yagl_thread_state *cur_ts,
    GLboolean red,
    GLboolean green,
    GLboolean blue,
    GLboolean alpha);
void yagl_host_glCullFace(struct yagl_thread_state *cur_ts,
    GLenum mode);
void yagl_host_glDepthFunc(struct yagl_thread_state *cur_ts,
    GLenum func);
void yagl_host_glDepthMask(struct yagl_thread_state *cur_ts,
    GLboolean flag);
void yagl_host_glDepthRangef(struct yagl_thread_state *cur_ts,
    GLclampf zNear,
    GLclampf zFar);
void yagl_host_glEnable(struct yagl_thread_state *cur_ts,
    GLenum cap);
void yagl_host_glDisable(struct yagl_thread_state *cur_ts,
    GLenum cap);
void yagl_host_glFlush(struct yagl_thread_state *cur_ts);
void yagl_host_glFrontFace(struct yagl_thread_state *cur_ts,
    GLenum mode);
void yagl_host_glGenerateMipmap(struct yagl_thread_state *cur_ts,
    GLenum target);
void yagl_host_glHint(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum mode);
void yagl_host_glLineWidth(struct yagl_thread_state *cur_ts,
    GLfloat width);
void yagl_host_glPixelStorei(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLint param);
void yagl_host_glPolygonOffset(struct yagl_thread_state *cur_ts,
    GLfloat factor,
    GLfloat units);
void yagl_host_glScissor(struct yagl_thread_state *cur_ts,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height);
void yagl_host_glStencilFunc(struct yagl_thread_state *cur_ts,
    GLenum func,
    GLint ref,
    GLuint mask);
void yagl_host_glStencilMask(struct yagl_thread_state *cur_ts,
    GLuint mask);
void yagl_host_glStencilOp(struct yagl_thread_state *cur_ts,
    GLenum fail,
    GLenum zfail,
    GLenum zpass);
void yagl_host_glSampleCoverage(struct yagl_thread_state *cur_ts,
    GLclampf value,
    GLboolean invert);
void yagl_host_glViewport(struct yagl_thread_state *cur_ts,
    GLint x,
    GLint y,
    GLsizei width,
    GLsizei height);
void yagl_host_glStencilFuncSeparate(struct yagl_thread_state *cur_ts,
    GLenum face,
    GLenum func,
    GLint ref,
    GLuint mask);
void yagl_host_glStencilMaskSeparate(struct yagl_thread_state *cur_ts,
    GLenum face,
    GLuint mask);
void yagl_host_glStencilOpSeparate(struct yagl_thread_state *cur_ts,
    GLenum face,
    GLenum fail,
    GLenum zfail,
    GLenum zpass);
void yagl_host_glPointSize(struct yagl_thread_state *cur_ts,
    GLfloat size);
void yagl_host_glAlphaFunc(struct yagl_thread_state *cur_ts,
    GLenum func,
    GLclampf ref);
void yagl_host_glMatrixMode(struct yagl_thread_state *cur_ts,
    GLenum mode);
void yagl_host_glLoadIdentity(struct yagl_thread_state *cur_ts);
void yagl_host_glPopMatrix(struct yagl_thread_state *cur_ts);
void yagl_host_glPushMatrix(struct yagl_thread_state *cur_ts);
void yagl_host_glRotatef(struct yagl_thread_state *cur_ts,
    GLfloat angle,
    GLfloat x,
    GLfloat y,
    GLfloat z);
void yagl_host_glTranslatef(struct yagl_thread_state *cur_ts,
    GLfloat x,
    GLfloat y,
    GLfloat z);
void yagl_host_glScalef(struct yagl_thread_state *cur_ts,
    GLfloat x,
    GLfloat y,
    GLfloat z);
void yagl_host_glOrthof(struct yagl_thread_state *cur_ts,
    GLfloat left,
    GLfloat right,
    GLfloat bottom,
    GLfloat top,
    GLfloat zNear,
    GLfloat zFar);
void yagl_host_glColor4f(struct yagl_thread_state *cur_ts,
    GLfloat red,
    GLfloat green,
    GLfloat blue,
    GLfloat alpha);
void yagl_host_glColor4ub(struct yagl_thread_state *cur_ts,
    GLubyte red,
    GLubyte green,
    GLubyte blue,
    GLubyte alpha);
void yagl_host_glNormal3f(struct yagl_thread_state *cur_ts,
    GLfloat nx,
    GLfloat ny,
    GLfloat nz);
void yagl_host_glPointParameterf(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLfloat param);
void yagl_host_glPointParameterfv(struct yagl_thread_state *cur_ts,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glFogf(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLfloat param);
void yagl_host_glFogfv(struct yagl_thread_state *cur_ts,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glFrustumf(struct yagl_thread_state *cur_ts,
    GLfloat left,
    GLfloat right,
    GLfloat bottom,
    GLfloat top,
    GLfloat zNear,
    GLfloat zFar);
void yagl_host_glLightf(struct yagl_thread_state *cur_ts,
    GLenum light,
    GLenum pname,
    GLfloat param);
void yagl_host_glLightfv(struct yagl_thread_state *cur_ts,
    GLenum light,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glGetLightfv(struct yagl_thread_state *cur_ts,
    GLenum light,
    GLenum pname,
    GLfloat *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glLightModelf(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLfloat param);
void yagl_host_glLightModelfv(struct yagl_thread_state *cur_ts,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glMaterialf(struct yagl_thread_state *cur_ts,
    GLenum face,
    GLenum pname,
    GLfloat param);
void yagl_host_glMaterialfv(struct yagl_thread_state *cur_ts,
    GLenum face,
    GLenum pname,
    const GLfloat *params, int32_t params_count);
void yagl_host_glGetMaterialfv(struct yagl_thread_state *cur_ts,
    GLenum face,
    GLenum pname,
    GLfloat *params, int32_t params_maxcount, int32_t *params_count);
void yagl_host_glShadeModel(struct yagl_thread_state *cur_ts,
    GLenum mode);
void yagl_host_glLogicOp(struct yagl_thread_state *cur_ts,
    GLenum opcode);
void yagl_host_glMultMatrixf(struct yagl_thread_state *cur_ts,
    const GLfloat *m, int32_t m_count);
void yagl_host_glLoadMatrixf(struct yagl_thread_state *cur_ts,
    const GLfloat *m, int32_t m_count);
void yagl_host_glClipPlanef(struct yagl_thread_state *cur_ts,
    GLenum plane,
    const GLfloat *equation, int32_t equation_count);
void yagl_host_glGetClipPlanef(struct yagl_thread_state *cur_ts,
    GLenum pname,
    GLfloat *eqn, int32_t eqn_maxcount, int32_t *eqn_count);
void yagl_host_glUpdateOffscreenImageYAGL(struct yagl_thread_state *cur_ts,
    GLuint texture,
    uint32_t width,
    uint32_t height,
    uint32_t bpp,
    const void *pixels, int32_t pixels_count);
void yagl_host_glGenUniformLocationYAGL(struct yagl_thread_state *cur_ts,
    uint32_t location,
    GLuint program,
    const GLchar *name, int32_t name_count);
void yagl_host_glDeleteUniformLocationsYAGL(struct yagl_thread_state *cur_ts,
    const uint32_t *locations, int32_t locations_count);

void yagl_host_glGetInternalformativ(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLenum internalformat,
    GLenum pname,
    GLsizei bufSize,
    GLint *params, int32_t params_maxcount, int32_t *params_count);

#endif
