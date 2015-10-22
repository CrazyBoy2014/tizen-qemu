/*
 * Interface definition header for Windows host mingw-w64.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * Sungmin Ha <sungmin82.ha@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#ifndef _MARU_CAMERA_WIN32_H_
#define _MARU_CAMERA_WIN32_H_

static const WCHAR HWCPinName[] = L"HWCInputPin\0";
static const WCHAR HWCFilterName[] = L"HWCFilter\0";

/* defines */
#define MAX_PIN_NAME     128
#define MAX_FILTER_NAME  128

#define DECLARE_INTERFACE2(i) \
   _COM_interface i { CONST_VTABLE struct i##Vtbl *lpVtbl; }; \
   typedef CONST_VTABLE struct i##Vtbl i##Vtbl; \
   CONST_VTABLE struct i##Vtbl
#define DECLARE_INTERFACE2_(i, b) DECLARE_INTERFACE2(i)

typedef LONGLONG REFERENCE_TIME;
typedef long OAFilterState;
typedef DWORD_PTR HSEMAPHORE;
typedef DWORD_PTR HEVENT;

/* Interface & Class GUIDs */
static const IID IID_IGrabCallback   = {0x4C337035,0xC89E,0x4B42,{0x9B,0x0C,0x36,0x74,0x44,0xDD,0x70,0xDD}};

EXTERN_C const IID CLSID_CaptureGraphBuilder2;
EXTERN_C const IID CLSID_VideoInputDeviceCategory;
EXTERN_C const IID CLSID_AudioRender;
EXTERN_C const IID CLSID_SystemDeviceEnum;
EXTERN_C const IID CLSID_AudioRendererCategory;
EXTERN_C const IID CLSID_FilterGraph;
EXTERN_C const IID CLSID_InfTee;
EXTERN_C const IID CLSID_VideoMixingRenderer9;
EXTERN_C const IID CLSID_MemoryAllocator;

/* other types GUIDs*/
EXTERN_C const IID MEDIATYPE_Audio;
EXTERN_C const IID MEDIATYPE_Video;
EXTERN_C const IID MEDIATYPE_Stream;
EXTERN_C const IID MEDIASUBTYPE_PCM;
EXTERN_C const IID MEDIASUBTYPE_WAVE;
EXTERN_C const IID MEDIASUBTYPE_Avi;
EXTERN_C const IID MEDIASUBTYPE_RGB32;
EXTERN_C const IID MEDIASUBTYPE_YV12;
EXTERN_C const IID MEDIASUBTYPE_YUY2;
EXTERN_C const IID MEDIASUBTYPE_I420;
EXTERN_C const IID MEDIASUBTYPE_YUYV;
EXTERN_C const IID FORMAT_WaveFormatEx;
EXTERN_C const IID FORMAT_VideoInfo;
EXTERN_C const IID FORMAT_VideoInfo2;
EXTERN_C const IID PIN_CATEGORY_CAPTURE;
EXTERN_C const IID PIN_CATEGORY_PREVIEW;

#define MEDIATYPE_NULL       GUID_NULL
#define MEDIASUBTYPE_NULL    GUID_NULL

#define INTERFACE IGrabCallback
DECLARE_INTERFACE_(IGrabCallback, IUnknown)
{
    STDMETHOD(QueryInterface)(THIS_ REFIID, PVOID *) PURE;
    STDMETHOD_(ULONG, AddRef)(THIS) PURE;
    STDMETHOD_(ULONG, Release)(THIS) PURE;
    STDMETHOD(Grab)(THIS_ ULONG,BYTE*) PURE;
};
#undef INTERFACE

#ifdef COBJMACROS
#define IGrabCallback_QueryInterface(T,a,b) (T)->lpVtbl->QueryInterface(T,a,b)
#define IGrabCallback_AddRef(T) (T)->lpVtbl->AddRef(T)
#define IGrabCallback_Release(T) (T)->lpVtbl->Release(T)
#define IGrabCallback_Grab(T,a,b) (T)->lpVtbl->Grab(T,a,b)
#endif /* COBJMACROS */

#include "emulator_common.h"

#ifdef __MINGW_W64__
#include <strmif.h>
#include <control.h>
#include <amvideo.h>
#else
#include "maru_camera_win32_legacy.h"
#endif

#endif /* _MARU_CAMERA_WIN32_H_ */
