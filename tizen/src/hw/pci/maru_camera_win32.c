/*
 * Implementation of MARU Virtual Camera device by PCI bus on Windows.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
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


#include "qemu-common.h"
#include "sysemu/hax.h"
#include "maru_camera.h"
#include "debug_ch.h"

#define CINTERFACE
#define COBJMACROS
#include "ocidl.h"
#include "errors.h"      /* for VFW_E_XXXX */
#include "mmsystem.h"    /* for MAKEFOURCC macro */
#include "maru_camera_win32.h"
#include "videodev2_min.h"
#include "maru_camera_convert.h"

MULTI_DEBUG_CHANNEL(tizen, camera);

/*
 * COM Interface implementations
 *
 */

#define SAFE_RELEASE(x) \
    do { \
        if (x) { \
            (x)->lpVtbl->Release(x); \
            x = NULL; \
        } \
    } while (0)

typedef HRESULT (STDAPICALLTYPE *CallbackFn)(MaruCamState *pState,
                                             ULONG dwSize, BYTE *pBuffer);

/*
 * HWCGrabCallback
 */

typedef struct HWCGrabCallback {
    IGrabCallback IGrabCallback_iface;
    long m_cRef;
    MaruCamState *m_pState;
    CallbackFn m_pCallback;
    STDMETHODIMP (*SetCallback)(IGrabCallback *iface, CallbackFn pCallbackFn);
    STDMETHODIMP (*SetState)(IGrabCallback *iface, MaruCamState *pState);
} HWCGrabCallback;

static inline HWCGrabCallback *impl_from_IGrabCallback(IGrabCallback *iface)
{
    return CONTAINING_RECORD(iface, HWCGrabCallback, IGrabCallback_iface);
}

static STDMETHODIMP HWCGrabCallback_QueryInterface(IGrabCallback *iface,
                                                   REFIID riid, void **ppv)
{
    if (IsEqualIID(riid, &IID_IUnknown)) {
        *ppv = (IUnknown *)iface;
    } else if (IsEqualIID(riid, &IID_IGrabCallback)) {
        *ppv = (IGrabCallback *)iface;
    } else {
        *ppv = NULL;
        return E_NOINTERFACE;
    }

    IGrabCallback_AddRef(iface);
    return S_OK;
}

static STDMETHODIMP_(ULONG) HWCGrabCallback_AddRef(IGrabCallback *iface)
{
    HWCGrabCallback *This = impl_from_IGrabCallback(iface);

    return InterlockedIncrement(&This->m_cRef);
}

static STDMETHODIMP_(ULONG) HWCGrabCallback_Release(IGrabCallback *iface)
{
    HWCGrabCallback *This = impl_from_IGrabCallback(iface);

    if (InterlockedDecrement(&This->m_cRef) == 0) {
        This->m_pCallback = NULL;
        This->m_pState = NULL;
        g_free((void *)This);
        This = NULL;
        return 0;
    }

    return This->m_cRef;
}

static STDMETHODIMP HWCGrabCallback_Grab(IGrabCallback *iface,
                                         ULONG dwSize, BYTE *pBuffer)
{
    HWCGrabCallback *This = impl_from_IGrabCallback(iface);

    if (This->m_pCallback) {
        HRESULT hr = This->m_pCallback(This->m_pState, dwSize, pBuffer);
        if (FAILED(hr)) {
            return E_FAIL;
        } else {
            return S_OK;
        }
    }

    return E_FAIL;
}

static STDMETHODIMP HWCGrabCallback_SetCallback(IGrabCallback *iface,
                                                CallbackFn pCallbackFn)
{
    HWCGrabCallback *This = impl_from_IGrabCallback(iface);

    This->m_pCallback = pCallbackFn;
    return S_OK;
}

static STDMETHODIMP HWCGrabCallback_SetState(IGrabCallback *iface,
                                             MaruCamState *pState)
{
    HWCGrabCallback *This = impl_from_IGrabCallback(iface);

    This->m_pState = pState;
    return S_OK;
}

static IGrabCallbackVtbl HWCGrabCallback_Vtbl = {
        HWCGrabCallback_QueryInterface,
        HWCGrabCallback_AddRef,
        HWCGrabCallback_Release,
        HWCGrabCallback_Grab
};

static STDMETHODIMP HWCGrabCallback_Construct(IGrabCallback **ppv)
{
    HWCGrabCallback *This =
            (HWCGrabCallback *)g_malloc0(sizeof(HWCGrabCallback));

    if (!This) {
        ERR("failed to HWCGrabCallback_Construct, E_OUTOFMEMORY\n");
        return E_OUTOFMEMORY;
    }

    This->IGrabCallback_iface.lpVtbl = &HWCGrabCallback_Vtbl;
    This->m_cRef = 1;
    This->m_pCallback = NULL;
    This->SetCallback = HWCGrabCallback_SetCallback;
    This->SetState = HWCGrabCallback_SetState;
    *ppv = &This->IGrabCallback_iface;
    return S_OK;
}

/*
 * HWCPin
 */

typedef struct HWCInPin {
    IPin IPin_iface;
    IMemInputPin IMemInputPin_iface;
    IBaseFilter *m_pCFilter;
    IPin *m_pConnectedPin;
    IGrabCallback *m_pCallback;
    IMemAllocator *m_pAllocator;
    BOOL m_bReadOnly;
    long m_cRef;
    STDMETHODIMP (*SetGrabCb)(IPin *iface, IGrabCallback *pCaptureCB);
} HWCInPin;

static inline HWCInPin *impl_from_IPin(IPin *iface)
{
    return CONTAINING_RECORD(iface, HWCInPin, IPin_iface);
}

static inline HWCInPin *impl_from_IMemInputPin(IMemInputPin *iface)
{
    return CONTAINING_RECORD(iface, HWCInPin, IMemInputPin_iface);
}

static STDMETHODIMP HWCPin_QueryInterface(IPin *iface, REFIID riid, void **ppv)
{
    HWCInPin *This = impl_from_IPin(iface);

    if (IsEqualIID(riid, &IID_IUnknown)) {
        *ppv = (IUnknown *)(&This->IPin_iface);
        IPin_AddRef((IPin *)*ppv);
    } else if (IsEqualIID(riid, &IID_IPin)) {
        *ppv = (IPin *)(&This->IPin_iface);
        IPin_AddRef((IPin *)*ppv);
    } else if (IsEqualIID(riid, &IID_IMemInputPin)) {
        *ppv = (IMemInputPin *)(&This->IMemInputPin_iface);
        IPin_AddRef((IMemInputPin *)*ppv);
    } else {
        *ppv = NULL;
        return E_NOINTERFACE;
    }

    return S_OK;
}

static STDMETHODIMP_(ULONG) HWCPin_AddRef(IPin *iface)
{
    HWCInPin *This = impl_from_IPin(iface);

    return InterlockedIncrement(&This->m_cRef);
}

static STDMETHODIMP_(ULONG) HWCPin_Release(IPin *iface)
{
    HWCInPin *This = impl_from_IPin(iface);

    if (InterlockedDecrement(&This->m_cRef) == 0) {
        if (This->m_pCallback) {
            SAFE_RELEASE(This->m_pCallback);
        }
        if (This->m_pConnectedPin) {
            SAFE_RELEASE(This->m_pConnectedPin);
        }
        if (This->m_pAllocator) {
            IMemAllocator_Decommit(This->m_pAllocator);
            SAFE_RELEASE(This->m_pAllocator);
        }
        g_free((void *)This);
        This = NULL;
        return 0;
    }
    return This->m_cRef;
}

static STDMETHODIMP HWCPin_Connect(IPin *iface,
                                   IPin *pReceivePin,
                                   const AM_MEDIA_TYPE *pmt)
{
    HWCInPin *This = impl_from_IPin(iface);

    if (!pReceivePin) {
        return E_POINTER;
    }

    if (This->m_pConnectedPin) {
        return VFW_E_ALREADY_CONNECTED;
    }

    if (!pmt) {
        return S_OK;
    }
    return S_FALSE;
}

static STDMETHODIMP HWCPin_ReceiveConnection(IPin *iface, IPin *pConnector,
                                             const AM_MEDIA_TYPE *pmt)
{
    PIN_DIRECTION pd;
    FILTER_STATE fs;
    HWCInPin *This = impl_from_IPin(iface);

    if (pConnector == NULL || pmt == NULL) {
        return E_POINTER;
    }

    if (This->m_pConnectedPin) {
        return VFW_E_ALREADY_CONNECTED;
    }
    IBaseFilter_GetState(This->m_pCFilter, 0, &fs);
    if (fs != State_Stopped) {
        return VFW_E_NOT_STOPPED;
    }
    IPin_QueryDirection(pConnector, &pd);
    if (pd == PINDIR_INPUT) {
        return VFW_E_INVALID_DIRECTION;
    }

    This->m_pConnectedPin = pConnector;
    IPin_AddRef(This->m_pConnectedPin);
    return S_OK;
}

static STDMETHODIMP HWCPin_Disconnect(IPin *iface)
{
    HWCInPin *This = impl_from_IPin(iface);

    HRESULT hr;
    FILTER_STATE fs;
    IBaseFilter_GetState(This->m_pCFilter, 0, &fs);
    if (fs != State_Stopped) {
        return VFW_E_NOT_STOPPED;
    }
    if (This->m_pConnectedPin == NULL) {
        hr = S_FALSE;
    } else {
        if (This->m_pAllocator) {
            hr = IMemAllocator_Decommit(This->m_pAllocator);
            if (FAILED(hr)) {
                return hr;
            }
            SAFE_RELEASE(This->m_pAllocator);
        }
        SAFE_RELEASE(This->m_pConnectedPin);
        hr = S_OK;
    }
    return hr;
}

static STDMETHODIMP HWCPin_ConnectedTo(IPin *iface, IPin **ppPin)
{
    HWCInPin *This = impl_from_IPin(iface);

    if (ppPin == NULL) {
        return E_POINTER;
    }

    if (This->m_pConnectedPin == NULL) {
        *ppPin = NULL;
        return VFW_E_NOT_CONNECTED;
    } else {
        *ppPin = This->m_pConnectedPin;
        IPin_AddRef(This->m_pConnectedPin);
    }
    return S_OK;
}

static STDMETHODIMP HWCPin_ConnectionMediaType(IPin *iface, AM_MEDIA_TYPE *pmt)
{
    if (pmt == NULL) {
        return E_POINTER;
    }
    return VFW_E_NOT_CONNECTED;
}

static STDMETHODIMP HWCPin_QueryPinInfo(IPin *iface, PIN_INFO *pInfo)
{
    HWCInPin *This = impl_from_IPin(iface);

    if (pInfo == NULL) {
        return E_POINTER;
    }

    pInfo->pFilter = This->m_pCFilter;
    if (This->m_pCFilter) {
        IBaseFilter_AddRef(This->m_pCFilter);
    }
    memcpy((void *)pInfo->achName, (void *)HWCPinName, sizeof(HWCPinName));
    pInfo->dir = PINDIR_INPUT;
    return S_OK;
}

static STDMETHODIMP HWCPin_QueryDirection(IPin *iface, PIN_DIRECTION *pPinDir)
{
    if (pPinDir == NULL) {
        return E_POINTER;
    }
    *pPinDir = PINDIR_INPUT;
    return S_OK;
}

static STDMETHODIMP HWCPin_QueryId(IPin *iface, LPWSTR *Id)
{
    PVOID pId;
    if (Id == NULL) {
        return E_POINTER;
    }
    pId = CoTaskMemAlloc(sizeof(HWCPinName));
    memcpy((void *)pId, (void *)HWCPinName, sizeof(HWCPinName));
    *Id = (LPWSTR)pId;
    return S_OK;
}

static STDMETHODIMP HWCPin_QueryAccept(IPin *iface, const AM_MEDIA_TYPE *pmt)
{
    if (pmt == NULL) {
        return E_POINTER;
    }
    return S_OK;
}

static STDMETHODIMP HWCPin_EnumMediaTypes(IPin *iface,
                                          IEnumMediaTypes **ppEnum)
{
    if (ppEnum == NULL) {
            return E_POINTER;
    }
    return E_NOTIMPL;
}

static STDMETHODIMP HWCPin_QueryInternalConnections(IPin *iface,
                                                    IPin **ppPin,
                                                    ULONG *nPin)
{
    return E_NOTIMPL;
}

static STDMETHODIMP HWCPin_EndOfStream(IPin *iface)
{
    return S_OK;
}

static STDMETHODIMP HWCPin_BeginFlush(IPin *iface)
{
    return S_OK;
}

static STDMETHODIMP HWCPin_EndFlush(IPin *iface)
{
    return S_OK;
}

static STDMETHODIMP HWCPin_NewSegment(IPin *iface, REFERENCE_TIME tStart,
                                      REFERENCE_TIME tStop, double dRate)
{
    return S_OK;
}

static STDMETHODIMP HWCMemInputPin_QueryInterface(IMemInputPin *iface,
                                                  REFIID riid, void **ppv)
{
    HWCInPin *This = impl_from_IMemInputPin(iface);

    if (IsEqualIID(riid, &IID_IUnknown)) {
        *ppv = (IUnknown *)(&This->IMemInputPin_iface);
        IPin_AddRef((IPin *)*ppv);
    } else if (IsEqualIID(riid, &IID_IPin)) {
        *ppv = (IPin *)(&This->IPin_iface);
        IPin_AddRef((IPin *)*ppv);
    } else if (IsEqualIID(riid, &IID_IMemInputPin)) {
        *ppv = (IMemInputPin *)(&This->IMemInputPin_iface);
        IPin_AddRef((IMemInputPin *)*ppv);
    } else {
        *ppv = NULL;
        return E_NOINTERFACE;
    }

    return S_OK;
}

static STDMETHODIMP_(ULONG) HWCMemInputPin_AddRef(IMemInputPin *iface)
{
    HWCInPin *This = impl_from_IMemInputPin(iface);

    return InterlockedIncrement(&This->m_cRef);
}

static STDMETHODIMP_(ULONG) HWCMemInputPin_Release(IMemInputPin *iface)
{
    HWCInPin *This = impl_from_IMemInputPin(iface);

    if (InterlockedDecrement(&This->m_cRef) == 0) {
        if (This->m_pCallback) {
            SAFE_RELEASE(This->m_pCallback);
        }
        if (This->m_pConnectedPin) {
            SAFE_RELEASE(This->m_pConnectedPin);
        }
        if (This->m_pAllocator) {
            IMemAllocator_Decommit(This->m_pAllocator);
            SAFE_RELEASE(This->m_pAllocator);
        }
        g_free((void *)This);
        This = NULL;
        return 0;
    }
    return This->m_cRef;
}

static STDMETHODIMP HWCMemInputPin_GetAllocator(IMemInputPin *iface,
                                                IMemAllocator **ppAllocator)
{
    HWCInPin *This = impl_from_IMemInputPin(iface);

    if (ppAllocator == NULL) {
        return E_POINTER;
    }

    if (This->m_pAllocator == NULL) {
        HRESULT hr = CoCreateInstance(&CLSID_MemoryAllocator, NULL,
                                        CLSCTX_INPROC_SERVER,
                                        &IID_IMemAllocator,
                                        (void **)&(This->m_pAllocator));
        if (FAILED(hr)) {
            ERR("Failed to CoCreateInstance for retrieving MemoryAllocator\n");
            return hr;
        }
    }
    assert(This->m_pAllocator != NULL);
    *ppAllocator = This->m_pAllocator;
    IMemAllocator_AddRef(This->m_pAllocator);

    return S_OK;
}

static STDMETHODIMP HWCMemInputPin_NotifyAllocator(IMemInputPin *iface,
                                                   IMemAllocator *pAllocator,
                                                   BOOL bReadOnly)
{
    HWCInPin *This = impl_from_IMemInputPin(iface);

    if (pAllocator == NULL) {
        return E_POINTER;
    }

    IMemAllocator *pOldAllocator = This->m_pAllocator;
    IMemAllocator_AddRef(pAllocator);
    This->m_pAllocator = pAllocator;

    if (pOldAllocator != NULL) {
        SAFE_RELEASE(pOldAllocator);
    }

    This->m_bReadOnly = bReadOnly;

    return S_OK;
}

static STDMETHODIMP HWCMemInputPin_GetAllocatorRequirements(
                                   IMemInputPin *iface,
                                   ALLOCATOR_PROPERTIES *pProps)
{
    return E_NOTIMPL;
}

static STDMETHODIMP HWCMemInputPin_Receive(IMemInputPin *iface,
                                           IMediaSample *pSample)
{
    HWCInPin *This = impl_from_IMemInputPin(iface);

    if (pSample == NULL) {
        ERR("pSample is NULL\n");
        return E_POINTER;
    }
    if (This->m_pCallback != NULL) {
        HRESULT hr;
        BYTE *pBuffer = NULL;
        DWORD dwSize = 0;
        dwSize = IMediaSample_GetSize(pSample);
        hr = IMediaSample_GetPointer(pSample, &pBuffer);
        if (FAILED(hr)) {
            ERR("Receive function : "
                "failed to IMediaSample_GetPointer, 0x%ld\n", hr);
            return hr;
        }
        hr = IGrabCallback_Grab(This->m_pCallback, dwSize, pBuffer);
        if (FAILED(hr)) {
            ERR("Receive function : failed to IGrabCallback_Grab, 0x%ld\n",
                hr);
            return hr;
        }
    }
    return S_OK;
}

static STDMETHODIMP HWCMemInputPin_ReceiveMultiple(IMemInputPin *iface,
                                                   IMediaSample **pSamples,
                                                   long nSamples,
                                                   long *nSamplesProcessed)
{
    HRESULT hr = S_OK;

    if (pSamples == NULL) {
        return E_POINTER;
    }

    *nSamplesProcessed = 0;

    while (nSamples-- > 0) {
        hr = IMemInputPin_Receive(iface, pSamples[*nSamplesProcessed]);
        if (hr != S_OK) {
            break;
        }
        (*nSamplesProcessed)++;
    }
    return hr;
}

static STDMETHODIMP HWCMemInputPin_ReceiveCanBlock(IMemInputPin *iface)
{
    return S_FALSE;
}

static STDMETHODIMP HWCPin_SetCallback(IPin *iface, IGrabCallback *pCaptureCB)
{
    HWCInPin *This = impl_from_IPin(iface);

    if (pCaptureCB == NULL) {
        SAFE_RELEASE(This->m_pCallback);
    } else {
        This->m_pCallback = pCaptureCB;
        IGrabCallback_AddRef(This->m_pCallback);
    }

    return S_OK;
}


static IPinVtbl HWCPin_Vtbl = {
    HWCPin_QueryInterface,
    HWCPin_AddRef,
    HWCPin_Release,
    HWCPin_Connect,
    HWCPin_ReceiveConnection,
    HWCPin_Disconnect,
    HWCPin_ConnectedTo,
    HWCPin_ConnectionMediaType,
    HWCPin_QueryPinInfo,
    HWCPin_QueryDirection,
    HWCPin_QueryId,
    HWCPin_QueryAccept,
    HWCPin_EnumMediaTypes,
    HWCPin_QueryInternalConnections,
    HWCPin_EndOfStream,
    HWCPin_BeginFlush,
    HWCPin_EndFlush,
    HWCPin_NewSegment
};

static IMemInputPinVtbl HWCMemInputPin_Vtbl = {
    HWCMemInputPin_QueryInterface,
    HWCMemInputPin_AddRef,
    HWCMemInputPin_Release,
    HWCMemInputPin_GetAllocator,
    HWCMemInputPin_NotifyAllocator,
    HWCMemInputPin_GetAllocatorRequirements,
    HWCMemInputPin_Receive,
    HWCMemInputPin_ReceiveMultiple,
    HWCMemInputPin_ReceiveCanBlock
};

static STDMETHODIMP HWCInPin_Construct(IBaseFilter *pFilter, IPin **ppv)
{
    HWCInPin *This = (HWCInPin *)g_malloc0(sizeof(HWCInPin));

    if (!This) {
        ERR("failed to HWCInPin_Construct, E_OUTOFMEMORY\n");
        return E_OUTOFMEMORY;
    }

    This->IPin_iface.lpVtbl = &HWCPin_Vtbl;
    This->IMemInputPin_iface.lpVtbl = &HWCMemInputPin_Vtbl;
    This->m_bReadOnly = FALSE;
    This->m_pCFilter = pFilter;
    This->m_pConnectedPin = NULL;
    This->m_pCallback = NULL;
    This->m_pAllocator = NULL;
    This->m_cRef = 1;
    This->SetGrabCb = HWCPin_SetCallback;
    *ppv = &This->IPin_iface;

    return S_OK;
}

/*
 * HWCEnumPins
 */

typedef struct HWCEnumPins {
    IEnumPins IEnumPins_iface;
    IBaseFilter *m_pFilter;
    int m_nPos;
    long m_cRef;
} HWCEnumPins;

static inline HWCEnumPins *impl_from_IEnumPins(IEnumPins *iface)
{
    return CONTAINING_RECORD(iface, HWCEnumPins, IEnumPins_iface);
}

static STDMETHODIMP HWCEnumPins_QueryInterface(IEnumPins *iface,
                                               REFIID riid, void **ppv)
{
    if (ppv == NULL) {
        return E_POINTER;
    }

    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IEnumPins)) {
        *ppv = iface;
    } else {
        *ppv = NULL;
        return E_NOINTERFACE;
    }

    IEnumPins_AddRef(iface);
    return S_OK;
}

static STDMETHODIMP_(ULONG) HWCEnumPins_AddRef(IEnumPins *iface)
{
    HWCEnumPins *This = impl_from_IEnumPins(iface);

    return InterlockedIncrement(&This->m_cRef);
}

static STDMETHODIMP_(ULONG) HWCEnumPins_Release(IEnumPins *iface)
{
    HWCEnumPins *This = impl_from_IEnumPins(iface);

    if (InterlockedDecrement(&This->m_cRef) == 0) {
        if (This->m_pFilter) {
            SAFE_RELEASE(This->m_pFilter);
        }
        This->m_nPos = 0;
        g_free((void *)This);
        This = NULL;
        return 0;
    }
    return This->m_cRef;
}

static STDMETHODIMP HWCEnumPins_Next(IEnumPins *iface, ULONG cPins,
                                     IPin **ppPins, ULONG *pcFetched)
{
    ULONG fetched;
    HWCEnumPins *This = impl_from_IEnumPins(iface);

    if (ppPins == NULL) {
        return E_POINTER;
    }

    if (This->m_nPos < 1 && cPins > 0) {
        IPin *pPin;
        IBaseFilter_FindPin(This->m_pFilter, HWCPinName, &pPin);
        *ppPins = pPin;
        fetched = 1;
        This->m_nPos++;
    } else {
        fetched = 0;
    }

    if (pcFetched != NULL) {
        *pcFetched = fetched;
    }

    return (fetched == cPins) ? S_OK : S_FALSE;
}

static STDMETHODIMP HWCEnumPins_Skip(IEnumPins *iface, ULONG cPins)
{
    HWCEnumPins *This = impl_from_IEnumPins(iface);
    This->m_nPos += cPins;
    return (This->m_nPos >= 1) ? S_FALSE : S_OK;
}

static STDMETHODIMP HWCEnumPins_Reset(IEnumPins *iface)
{
    HWCEnumPins *This = impl_from_IEnumPins(iface);
    This->m_nPos = 0;
    return S_OK;
}

static STDMETHODIMP HWCEnumPins_Construct(IBaseFilter *pFilter,
                                          int nPos, IEnumPins **ppv);

static STDMETHODIMP HWCEnumPins_Clone(IEnumPins *iface, IEnumPins **ppEnum)
{
    HWCEnumPins *This = impl_from_IEnumPins(iface);

    if (ppEnum == NULL) {
        return E_POINTER;
    }

    HWCEnumPins_Construct(This->m_pFilter, This->m_nPos, ppEnum);
    if (*ppEnum == NULL) {
        ERR("failed to HWCEnumPins_Construct in clone, E_OUTOFMEMORY\n");
        return E_OUTOFMEMORY;
    }

    return S_OK;
}

static IEnumPinsVtbl HWCEnumPins_Vtbl = {
    HWCEnumPins_QueryInterface,
    HWCEnumPins_AddRef,
    HWCEnumPins_Release,
    HWCEnumPins_Next,
    HWCEnumPins_Skip,
    HWCEnumPins_Reset,
    HWCEnumPins_Clone
};


static STDMETHODIMP HWCEnumPins_Construct(IBaseFilter *pFilter,
                                          int nPos, IEnumPins **ppv)
{
    HWCEnumPins *This = (HWCEnumPins *)g_malloc0(sizeof(HWCEnumPins));

    if (!This) {
        ERR("failed to HWCEnumPins_Construct, E_OUTOFMEMORY\n");
        return E_OUTOFMEMORY;
    }

    This->IEnumPins_iface.lpVtbl = &HWCEnumPins_Vtbl;
    This->m_pFilter = pFilter;
    if (This->m_pFilter) {
        IBaseFilter_AddRef(This->m_pFilter);
    }
    This->m_cRef = 1;
    This->m_nPos = nPos;
    *ppv = &This->IEnumPins_iface;

    return S_OK;
}

/*
 * HWCFilter
 */

typedef struct HWCFilter {
    IBaseFilter IBaseFilter_iface;
    IPin *m_pPin;
    IFilterGraph *m_pFilterGraph;
    FILTER_STATE m_state;
    long m_cRef;
} HWCFilter;

static inline HWCFilter *impl_from_IBaseFilter(IBaseFilter *iface)
{
    return CONTAINING_RECORD(iface, HWCFilter, IBaseFilter_iface);
}

static STDMETHODIMP HWCFilter_QueryInterface(IBaseFilter *iface,
                                             REFIID riid, void **ppv)
{
    if (IsEqualIID(riid, &IID_IUnknown)) {
        *ppv = (IUnknown *)iface;
    } else if (IsEqualIID(riid, &IID_IPersist)) {
        *ppv = (IPersist *)iface;
    } else if (IsEqualIID(riid, &IID_IMediaFilter)) {
        *ppv = (IMediaFilter *)iface;
    } else if (IsEqualIID(riid, &IID_IBaseFilter)) {
        *ppv = (IBaseFilter *)iface;
    } else {
        *ppv = NULL;
        return E_NOINTERFACE;
    }

    IBaseFilter_AddRef(iface);
    return S_OK;
}

static STDMETHODIMP_(ULONG) HWCFilter_AddRef(IBaseFilter *iface)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    return InterlockedIncrement(&This->m_cRef);
}

static STDMETHODIMP_(ULONG) HWCFilter_Release(IBaseFilter *iface)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    if (InterlockedDecrement(&This->m_cRef) == 0) {
        if (This->m_pPin) {
            SAFE_RELEASE(This->m_pPin);
        }
        g_free((void *)This);
        This = NULL;
        return 0;
    }
    return This->m_cRef;
}

static STDMETHODIMP HWCFilter_GetClassID(IBaseFilter *iface, CLSID *pClsID)
{
    if (pClsID == NULL) {
        return E_POINTER;
    }
    return E_NOTIMPL;
}

static STDMETHODIMP HWCFilter_GetState(IBaseFilter *iface, DWORD dwMSecs,
                                       FILTER_STATE *State)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);
    *State = This->m_state;
    return S_OK;
}

static STDMETHODIMP HWCFilter_SetSyncSource(IBaseFilter *iface,
                                            IReferenceClock *pClock)
{
    return S_OK;
}

static STDMETHODIMP HWCFilter_GetSyncSource(IBaseFilter *iface,
                                            IReferenceClock **pClock)
{
    *pClock = NULL;
    return S_OK;
}

static STDMETHODIMP HWCFilter_Stop(IBaseFilter *iface)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    IPin_EndFlush(This->m_pPin);
    This->m_state = State_Stopped;
    return S_OK;
}

static STDMETHODIMP HWCFilter_Pause(IBaseFilter *iface)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);
    This->m_state = State_Paused;
    return S_OK;
}

static STDMETHODIMP HWCFilter_Run(IBaseFilter *iface, REFERENCE_TIME tStart)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    if (This->m_state == State_Stopped) {
        HRESULT hr;
        hr = IBaseFilter_Pause(iface);
        if (FAILED(hr)) {
            ERR("HWCFilter_Run : Failed to IBaseFilter_Pause, ret=0xld%\n", hr);
            return hr;
        }
    }

    This->m_state = State_Running;
    return S_OK;
}

static STDMETHODIMP HWCFilter_EnumPins(IBaseFilter *iface, IEnumPins **ppEnum)
{
    if (ppEnum == NULL) {
        return E_POINTER;
    }

    HWCEnumPins_Construct(iface, 0, ppEnum);
    return *ppEnum == NULL ? E_OUTOFMEMORY : S_OK;
}

static STDMETHODIMP HWCFilter_FindPin(IBaseFilter *iface, LPCWSTR Id,
                                      IPin **ppPin)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    if (ppPin == NULL) {
        return E_POINTER;
    }

    if (memcmp((void *)Id, (void *)HWCPinName, sizeof(HWCPinName))) {
        return VFW_E_NOT_FOUND;
    }

    if (!This->m_pPin) {
        HWCInPin_Construct(iface, &This->m_pPin);
    }
    *ppPin = This->m_pPin;

    IPin_AddRef(This->m_pPin);
    return S_OK;
}

static STDMETHODIMP HWCFilter_QueryFilterInfo(IBaseFilter *iface,
                                              FILTER_INFO *pInfo)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    if (pInfo == NULL) {
        return E_POINTER;
    }

    memcpy((void *)pInfo->achName,
           (void *)HWCFilterName,
           sizeof(HWCFilterName));
    pInfo->pGraph = This->m_pFilterGraph;
    if (This->m_pFilterGraph) {
        IFilterGraph_AddRef(This->m_pFilterGraph);
    }
    return S_OK;
}

static STDMETHODIMP HWCFilter_JoinFilterGraph(IBaseFilter *iface,
                                              IFilterGraph *pGraph,
                                              LPCWSTR pName)
{
    HWCFilter *This = impl_from_IBaseFilter(iface);

    This->m_pFilterGraph = pGraph;
    return S_OK;
}

static STDMETHODIMP HWCFilter_QueryVendorInfo(IBaseFilter *iface,
                                              LPWSTR *pVendorInfo)
{
    return E_NOTIMPL;
}

static IBaseFilterVtbl HWCFilter_Vtbl = {
    HWCFilter_QueryInterface,
    HWCFilter_AddRef,
    HWCFilter_Release,
    HWCFilter_GetClassID,
    HWCFilter_Stop,
    HWCFilter_Pause,
    HWCFilter_Run,
    HWCFilter_GetState,
    HWCFilter_SetSyncSource,
    HWCFilter_GetSyncSource,
    HWCFilter_EnumPins,
    HWCFilter_FindPin,
    HWCFilter_QueryFilterInfo,
    HWCFilter_JoinFilterGraph,
    HWCFilter_QueryVendorInfo
};

static STDMETHODIMP HWCFilter_Construct(IBaseFilter **ppv)
{
    HWCFilter *This = (HWCFilter *)g_malloc0(sizeof(HWCFilter));

    if (!This) {
        ERR("failed to HWCFilter_Construct, E_OUTOFMEMORY\n");
        return E_OUTOFMEMORY;
    }

    This->IBaseFilter_iface.lpVtbl = &HWCFilter_Vtbl;
    This->m_pFilterGraph = NULL;
    This->m_state = State_Stopped;
    This->m_cRef = 1;
    HWCInPin_Construct(&This->IBaseFilter_iface, &This->m_pPin);
    *ppv = &This->IBaseFilter_iface;

    return S_OK;
}

/**********************************************************
 *
 * Virtual device implementations
 *
 **********************************************************/

static uint32_t support_fmts[] = {
    V4L2_PIX_FMT_YUYV,
    V4L2_PIX_FMT_YUV420,
    V4L2_PIX_FMT_YVU420,
};

struct MCFrame {
    uint32_t width;
    uint32_t height;
};

static struct MCFrame support_frames[] = {
    { 640, 480 },
    { 352, 288 },
    { 320, 240 },
    { 176, 144 },
    { 160, 120 },
};

struct MCControls {
    uint32_t id;
    uint32_t hit;
    long min;
    long max;
    long step;
    long init_val;
};

static struct MCControls ctrl_tbl[] = {
    { V4L2_CID_BRIGHTNESS, 0, },
    { V4L2_CID_CONTRAST, 0, },
    { V4L2_CID_SATURATION, 0, },
    { V4L2_CID_SHARPNESS, 0, },
};

typedef struct MCBackendWin {
    MaruCamBackend base;

    /*
     * Declaration variables for Win32 COM Interfaces
     */
    IGraphBuilder *pGB ;
    ICaptureGraphBuilder2 *pCGB;
    IMediaControl *pMC;
    IPin *pOutPin;
    IPin *pInPin;
    IBaseFilter *pDstFilter;
    IBaseFilter *pSrcFilter;
    IGrabCallback *pCallback;

    uint32_t ready_count;
    int32_t src_fmt;
    int32_t dst_width;
    int32_t dst_height;
    int32_t dst_fmt;
    void *buf;
} MCBackendWin;

/*
 * Helper functions - converting values
 */

static long value_convert_from_guest(long min, long max, long value)
{
    double rate = 0.0;
    long dist = 0, ret = 0;

    dist = max - min;

    if (dist < MARUCAM_CTRL_VALUE_MAX) {
        rate = (double)MARUCAM_CTRL_VALUE_MAX / (double)dist;
        ret = min + (int32_t)(value / rate);
    } else {
        rate = (double)dist / (double)MARUCAM_CTRL_VALUE_MAX;
        ret = min + (int32_t)(rate * value);
    }
    return ret;
}

static long value_convert_to_guest(long min, long max, long value)
{
    double rate  = 0.0;
    long dist = 0, ret = 0;

    dist = max - min;

    if (dist < MARUCAM_CTRL_VALUE_MAX) {
        rate = (double)MARUCAM_CTRL_VALUE_MAX / (double)dist;
        ret = (int32_t)((double)(value - min) * rate);
    } else {
        rate = (double)dist / (double)MARUCAM_CTRL_VALUE_MAX;
        ret = (int32_t)((double)(value - min) / rate);
    }

    return ret;
}

/*
 * Callback function for grab frames
 */
static STDMETHODIMP marucam_device_callbackfn(MaruCamState *state,
                                              ULONG dwSize, BYTE *pBuffer)
{
    void *tmp_buf;
    uint32_t width, height, fmt, imgsize;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    width = backend->dst_width;
    height = backend->dst_height;
    fmt = backend->dst_fmt;
    imgsize = get_sizeimage(fmt, width, height);

    if (imgsize > (uint32_t)dwSize) {
        ERR("Image size is mismatched\n");
        return E_FAIL;
    }

    if (convert_frame(backend->src_fmt, backend->dst_fmt, width, height,
                      (size_t)dwSize, pBuffer, backend->buf) > 0) {
        return E_FAIL;
    }

    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon) {
        if (backend->ready_count < MARUCAM_SKIPFRAMES) {
            /* skip a frame cause first some frame are distorted */
            ++backend->ready_count;
            TRACE("skip %d frame\n", backend->ready_count);
            qemu_mutex_unlock(&state->thread_mutex);
            return S_OK;
        }
        if (state->req_frame == 0) {
            TRACE("there is no request\n");
            qemu_mutex_unlock(&state->thread_mutex);
            return S_OK;
        }
        tmp_buf = state->fb_ptr + state->buf_size * (state->req_frame - 1);
        memcpy(tmp_buf, backend->buf, state->buf_size);
        state->req_frame = 0; /* clear request */
        state->isr |= 0x01;   /* set a flag of rasing a interrupt */
        qemu_bh_schedule(state->tx_bh);
    }
    qemu_mutex_unlock(&state->thread_mutex);
    return S_OK;
}

/*
 * Internal functions for manipulate interfaces
 */

static STDMETHODIMP_(void) CloseInterfaces(MCBackendWin *backend)
{
    if (backend->pMC) {
        backend->pMC->lpVtbl->Stop(backend->pMC);
    }

    if (backend->pOutPin) {
        backend->pOutPin->lpVtbl->Disconnect(backend->pOutPin);
    }

    SAFE_RELEASE(backend->pGB);
    SAFE_RELEASE(backend->pCGB);
    SAFE_RELEASE(backend->pMC);
    SAFE_RELEASE(backend->pOutPin);
    SAFE_RELEASE(backend->pInPin);
    SAFE_RELEASE(backend->pDstFilter);
    SAFE_RELEASE(backend->pSrcFilter);
    SAFE_RELEASE(backend->pCallback);
}

static STDMETHODIMP_(void) DeleteMediaType(AM_MEDIA_TYPE *pmt)
{
    if (pmt == NULL) {
        return;
    }

    if (pmt->cbFormat != 0) {
        CoTaskMemFree((PVOID)pmt->pbFormat);
        pmt->cbFormat = 0;
        pmt->pbFormat = NULL;
    }
    if (pmt->pUnk != NULL) {
        pmt->pUnk->lpVtbl->Release(pmt->pUnk);
        pmt->pUnk = NULL;
    }

    CoTaskMemFree((PVOID)pmt);
}

static STDMETHODIMP GetPin(IBaseFilter *pFilter,
                           PIN_DIRECTION PinDir, IPin **ppPin)
{
    HRESULT hr;
    IEnumPins *pEnum = NULL;
    IPin *pPin = NULL;

    if (ppPin == NULL) {
        return E_POINTER;
    }

    hr = pFilter->lpVtbl->EnumPins(pFilter, &pEnum);
    if (FAILED(hr)) {
        return hr;
    }

    while (pEnum->lpVtbl->Next(pEnum, 1, &pPin, 0) == S_OK) {
        PIN_DIRECTION PinDirThis;
        hr = pPin->lpVtbl->QueryDirection(pPin, &PinDirThis);
        if (FAILED(hr)) {
            SAFE_RELEASE(pPin);
            SAFE_RELEASE(pEnum);
            return hr;
        }
        if (PinDir == PinDirThis) {
            *ppPin = pPin;
            SAFE_RELEASE(pEnum);
            return S_OK;
        }
        SAFE_RELEASE(pPin);
    }

    SAFE_RELEASE(pEnum);
    return S_FALSE;
}

static STDMETHODIMP GraphBuilder_Init(MCBackendWin *backend)
{
    HRESULT hr;

    hr = CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC,
                          &IID_IGraphBuilder, (void **)&backend->pGB);
    if (FAILED(hr)) {
        ERR("Failed to create instance of GraphBuilder, 0x%x\n", hr);
        return hr;
    }

    hr = CoCreateInstance(&CLSID_CaptureGraphBuilder2, NULL, CLSCTX_INPROC,
                          &IID_ICaptureGraphBuilder2,
                          (void **)&backend->pCGB);
    if (FAILED(hr)) {
        ERR("Failed to create instance of CaptureGraphBuilder2, 0x%x\n", hr);
        return hr;
    }

    hr = backend->pCGB->lpVtbl->SetFiltergraph(backend->pCGB, backend->pGB);
    if (FAILED(hr)) {
        ERR("Failed to SetFiltergraph, 0x%x\n", hr);
        return hr;
    }

    hr = backend->pGB->lpVtbl->QueryInterface(backend->pGB, &IID_IMediaControl,
                                              (void **)&backend->pMC);
    if (FAILED(hr)) {
        ERR("Failed to QueryInterface for IMediaControl, 0x%x\n", hr);
        return hr;
    }

    hr = HWCGrabCallback_Construct(&backend->pCallback);
    if (backend->pCallback == NULL) {
        hr = E_OUTOFMEMORY;
    }

    hr = ((HWCGrabCallback *)(backend->pCallback))->SetCallback(
                backend->pCallback, (CallbackFn)marucam_device_callbackfn);
    hr = ((HWCGrabCallback *)(backend->pCallback))->SetState(
                backend->pCallback, backend->base.state);

    return hr;
}

static STDMETHODIMP BindSourceFilter(MCBackendWin *backend)
{
    HRESULT hr;
    ICreateDevEnum *pCreateDevEnum = NULL;
    IEnumMoniker *pEnumMK = NULL;
    IMoniker *pMoniKer;

    hr = CoCreateInstance(&CLSID_SystemDeviceEnum, NULL, CLSCTX_INPROC,
                          &IID_ICreateDevEnum,
                          (void **)&pCreateDevEnum);
    if (FAILED(hr)) {
        ERR("Failed to create instance of CreateDevEnum, 0x%x\n", hr);
        return hr;
    }

    hr = pCreateDevEnum->lpVtbl->CreateClassEnumerator(pCreateDevEnum,
                                      &CLSID_VideoInputDeviceCategory,
                                      &pEnumMK, 0);
    if (FAILED(hr)) {
        ERR("Failed to get VideoInputDeviceCategory, 0x%x\n", hr);
        SAFE_RELEASE(pCreateDevEnum);
        return hr;
    }

    if (!pEnumMK) {
        ERR("ClassEnumerator moniker is NULL\n");
        SAFE_RELEASE(pCreateDevEnum);
        return E_FAIL;
    }
    pEnumMK->lpVtbl->Reset(pEnumMK);

    hr = pEnumMK->lpVtbl->Next(pEnumMK, 1, &pMoniKer, NULL);
    if (hr == S_FALSE) {
        hr = E_FAIL;
    }
    if (SUCCEEDED(hr)) {
        IPropertyBag *pBag = NULL;
        hr = pMoniKer->lpVtbl->BindToStorage(pMoniKer, 0, 0,
                                             &IID_IPropertyBag,
                                             (void **)&pBag);
        if (SUCCEEDED(hr)) {
            VARIANT var;
            var.vt = VT_BSTR;
            hr = pBag->lpVtbl->Read(pBag, L"FriendlyName", &var, NULL);
            if (hr == NOERROR) {
                hr = pMoniKer->lpVtbl->BindToObject(pMoniKer, NULL, NULL,
                                               &IID_IBaseFilter,
                                               (void **)&backend->pSrcFilter);
                if (FAILED(hr)) {
                    ERR("Counldn't bind moniker to filter object!!\n");
                } else {
                    backend->pSrcFilter->lpVtbl->AddRef(backend->pSrcFilter);
                }
                SysFreeString(var.bstrVal);
            }
            SAFE_RELEASE(pBag);
        }
        SAFE_RELEASE(pMoniKer);
    }

    if (SUCCEEDED(hr)) {
        hr = backend->pGB->lpVtbl->AddFilter(backend->pGB,
                                             backend->pSrcFilter,
                                             L"Video Capture");
        if (hr != S_OK && hr != S_FALSE) {
            ERR("Counldn't add Video Capture filter to our graph!\n");
            SAFE_RELEASE(backend->pSrcFilter);
        }
    }
    SAFE_RELEASE(pEnumMK);
    SAFE_RELEASE(pCreateDevEnum);

    return hr;
}

static STDMETHODIMP BindTargetFilter(MCBackendWin *backend)
{
    HRESULT hr;
    hr = HWCFilter_Construct(&backend->pDstFilter);

    if (SUCCEEDED(hr) && backend->pDstFilter) {
        hr = backend->pGB->lpVtbl->AddFilter(backend->pGB,
                                             backend->pDstFilter,
                                             L"HWCFilter");
        if (FAILED(hr)) {
            ERR("Counldn't add HWCFilterr to our graph!\n");
            SAFE_RELEASE(backend->pDstFilter);
        }
    }
    return hr;
}

static STDMETHODIMP ConnectFilters(MCBackendWin *backend)
{
    IGraphBuilder *pGB = backend->pGB;
    IBaseFilter *pSrc = backend->pSrcFilter;
    IBaseFilter *pDst = backend->pDstFilter;
    IPin *pOut = backend->pOutPin;
    IPin *pIn = backend->pInPin;
    HRESULT hr;

    hr = GetPin(pSrc, PINDIR_OUTPUT , &pOut);
    if (FAILED(hr)) {
        ERR("Failed to get output pin. 0x%x\n", hr);
        return hr;
    }

    hr = GetPin(pDst, PINDIR_INPUT , &pIn);
    if (FAILED(hr)) {
        ERR("Failed to get input pin. 0x%x\n", hr);
        return hr;
    }

    hr = pGB->lpVtbl->Connect(pGB, pOut, pIn);
    if (FAILED(hr)) {
        ERR("Failed to connect pins. 0x%x\n", hr);
    }
    return hr;
}

static STDMETHODIMP DisconnectPins(MCBackendWin *backend)
{
    IGraphBuilder *pGB = backend->pGB;
    IPin *pOut = backend->pOutPin;
    IPin *pIn = backend->pInPin;
    HRESULT hr;

    hr = pGB->lpVtbl->Disconnect(pGB, pOut);
    if (FAILED(hr)) {
        ERR("Failed to disconnect output pin. 0x%x\n", hr);
        return hr;
    }

    hr = pGB->lpVtbl->Disconnect(pGB, pIn);
    if (FAILED(hr)) {
        ERR("Failed to disconnect input pin. 0x%x\n", hr);
    }

    return hr;
}

static STDMETHODIMP RemoveFilters(MCBackendWin *backend)
{
    IGraphBuilder *pGB = backend->pGB;
    IBaseFilter *pSrc = backend->pSrcFilter;
    IBaseFilter *pDst = backend->pDstFilter;
    HRESULT hr;

    hr = pGB->lpVtbl->RemoveFilter(pGB, pSrc);
    if (FAILED(hr)) {
        ERR("Failed to remove source filer. 0x%x\n", hr);
        return hr;
    }

    hr = pGB->lpVtbl->RemoveFilter(pGB, pDst);
    if (FAILED(hr)) {
        ERR("Failed to remove destination filer. 0x%x\n", hr);
    }

    return hr;
}

/* default fps is 15 */
#define MARUCAM_DEFAULT_FRAMEINTERVAL    666666

static STDMETHODIMP SetFormat(MCBackendWin *backend, uint32_t dwWidth,
                              uint32_t dwHeight, uint32_t dwDstFmt)
{
    HRESULT hr;
    IAMStreamConfig *pSConfig;
    int iCount = 0, iSize = 0;
    DWORD dwYUY2 = MAKEFOURCC('Y', 'U', 'Y', '2');
    DWORD dwI420 = MAKEFOURCC('I', '4', '2', '0');

    hr = backend->pCGB->lpVtbl->FindInterface(backend->pCGB,
                                              &PIN_CATEGORY_CAPTURE, 0,
                                              backend->pSrcFilter,
                                              &IID_IAMStreamConfig,
                                              (void **)&pSConfig);
    if (FAILED(hr)) {
        ERR("failed to FindInterface method\n");
        return hr;
    }

    hr = pSConfig->lpVtbl->GetNumberOfCapabilities(pSConfig, &iCount, &iSize);
    if (FAILED(hr)) {
        ERR("failed to GetNumberOfCapabilities method\n");
        SAFE_RELEASE(pSConfig);
        return hr;
    }

    if (iSize == sizeof(VIDEO_STREAM_CONFIG_CAPS)) {
        int iFormat = 0;
        for (iFormat = 0; iFormat < iCount; iFormat++) {
            VIDEO_STREAM_CONFIG_CAPS scc;
            AM_MEDIA_TYPE *pmtConfig;

            hr = pSConfig->lpVtbl->GetStreamCaps(pSConfig, iFormat,
                                                 &pmtConfig, (BYTE *)&scc);
            if (hr == S_OK) {
                if (IsEqualIID(&pmtConfig->formattype, &FORMAT_VideoInfo)) {
                    VIDEOINFOHEADER *pvi =
                                         (VIDEOINFOHEADER *)pmtConfig->pbFormat;
                    if ((pvi->bmiHeader.biWidth == (LONG)dwWidth) &&
                        (pvi->bmiHeader.biHeight == (LONG)dwHeight)) {
                        if (pvi->bmiHeader.biCompression == dwYUY2) {
                            backend->src_fmt = V4L2_PIX_FMT_YUYV;
                        } else if ((pvi->bmiHeader.biCompression == BI_RGB) &&
                                (pvi->bmiHeader.biBitCount == 24)) {
                            backend->src_fmt = V4L2_PIX_FMT_RGB24;
                        } else if (pvi->bmiHeader.biCompression == dwI420) {
                            backend->src_fmt = V4L2_PIX_FMT_YUV420;
                        } else { /* not support format */
                            DeleteMediaType(pmtConfig);
                            continue;
                        }
                        /* use minimum FPS(maximum frameinterval)
                           with non-VT system  */
#ifdef CONFIG_HAX
                        if (!hax_enabled()) {
                            pvi->AvgTimePerFrame =
                                    (REFERENCE_TIME)scc.MaxFrameInterval;
                        } else {
                            pvi->AvgTimePerFrame =
                                (REFERENCE_TIME)MARUCAM_DEFAULT_FRAMEINTERVAL;
                        }
#else
                        pvi->AvgTimePerFrame =
                                (REFERENCE_TIME)scc.MaxFrameInterval;
#endif
                        hr = pSConfig->lpVtbl->SetFormat(pSConfig, pmtConfig);
                        DeleteMediaType(pmtConfig);
                        break;
                    }
                }
                DeleteMediaType(pmtConfig);
            }
        }
        if (iFormat >= iCount) {
            ERR("Failed to Set format. "
                "Maybe connected webcam does not support the (%ldx%ld) "
                "resolution or image formats(YUY2, RGB24, I420).\n",
                dwWidth, dwHeight);
            hr = E_FAIL;
        }
    }
    SAFE_RELEASE(pSConfig);
    return hr;
}

static STDMETHODIMP QueryVideoProcAmp(MCBackendWin *backend, long nProperty,
                                      long *pMin, long *pMax,
                                      long *pStep, long *pDefault)
{
    HRESULT hr;
    long Flags;
    IAMVideoProcAmp *pProcAmp = NULL;

    hr = backend->pSrcFilter->lpVtbl->QueryInterface(backend->pSrcFilter,
                                                     &IID_IAMVideoProcAmp,
                                                     (void **)&pProcAmp);
    if (FAILED(hr)) {
        return hr;
    }

    hr = pProcAmp->lpVtbl->GetRange(pProcAmp, nProperty, pMin, pMax,
                                    pStep, pDefault, &Flags);

    SAFE_RELEASE(pProcAmp);
    return hr;
}

static STDMETHODIMP GetVideoProcAmp(MCBackendWin *backend,
                                    long nProperty, long *pValue)
{
    HRESULT hr;
    long Flags;
    IAMVideoProcAmp *pProcAmp = NULL;

    hr = backend->pSrcFilter->lpVtbl->QueryInterface(backend->pSrcFilter,
                                                     &IID_IAMVideoProcAmp,
                                                     (void **)&pProcAmp);
    if (FAILED(hr)) {
        return hr;
    }

    hr = pProcAmp->lpVtbl->Get(pProcAmp, nProperty, pValue, &Flags);
    if (FAILED(hr)) {
        ERR("Failed to get property for video\n");
    }

    SAFE_RELEASE(pProcAmp);
    return hr;
}

static STDMETHODIMP SetVideoProcAmp(MCBackendWin *backend,
                                    long nProperty, long value)
{
    HRESULT hr;

    IAMVideoProcAmp *pProcAmp = NULL;
    hr = backend->pSrcFilter->lpVtbl->QueryInterface(backend->pSrcFilter,
                                                     &IID_IAMVideoProcAmp,
                                                     (void **)&pProcAmp);
    if (FAILED(hr)) {
        return hr;
    }

    hr = pProcAmp->lpVtbl->Set(pProcAmp, nProperty, value,
                               VideoProcAmp_Flags_Manual);
    if (FAILED(hr)) {
        ERR("Failed to set property for video\n");
    }
    SAFE_RELEASE(pProcAmp);
    return hr;
}

static char *__wchar_to_char(const WCHAR *pwstr)
{
    char *pstr = NULL;
    int len = 0;

    len = wcslen(pwstr) + 1;
    pstr = (char *)g_malloc0(sizeof(char) * len);
    wcstombs(pstr, pwstr, len + 1);

    return pstr;
}

int marucam_device_check(void)
{
    struct timeval t1, t2;
    int ret = 0;
    char *device_name = NULL;
    HRESULT hr = E_FAIL;
    ICreateDevEnum *pCreateDevEnum = NULL;
    IGraphBuilder *pGB = NULL;
    ICaptureGraphBuilder2 *pCGB = NULL;
    IBaseFilter *pSrcFilter = NULL;
    IEnumMoniker *pEnumMK = NULL;
    IMoniker *pMoniKer = NULL;
    IAMStreamConfig *pSConfig = NULL;
    int iCount = 0, iSize = 0;

    gettimeofday(&t1, NULL);
    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        ERR("Failed to CoInitailizeEx\n");
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = CoCreateInstance(&CLSID_FilterGraph, NULL,
                          CLSCTX_INPROC,
                          &IID_IGraphBuilder,
                          (void **)&pGB);
    if (FAILED(hr)) {
        ERR("Failed to create GraphBuilder, 0x%x\n", hr);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = CoCreateInstance(&CLSID_CaptureGraphBuilder2, NULL,
                          CLSCTX_INPROC,
                          &IID_ICaptureGraphBuilder2,
                          (void **)&pCGB);
    if (FAILED(hr)) {
        ERR("Failed to create CaptureGraphBuilder2, 0x%x\n", hr);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = pCGB->lpVtbl->SetFiltergraph(pCGB, pGB);
    if (FAILED(hr)) {
        ERR("Failed to SetFiltergraph, 0x%x\n", hr);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = CoCreateInstance(&CLSID_SystemDeviceEnum, NULL,
                          CLSCTX_INPROC,
                          &IID_ICreateDevEnum,
                          (void **)&pCreateDevEnum);
    if (FAILED(hr)) {
        ERR("Failed to create instance of CLSID_SystemDeviceEnum\n");
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = pCreateDevEnum->lpVtbl->CreateClassEnumerator(pCreateDevEnum,
                                  &CLSID_VideoInputDeviceCategory, &pEnumMK, 0);
    if (FAILED(hr)) {
        ERR("Failed to create class enumerator\n");
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    if (!pEnumMK) {
        ERR("Class enumerator is NULL!!\n");
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }
    pEnumMK->lpVtbl->Reset(pEnumMK);

    hr = pEnumMK->lpVtbl->Next(pEnumMK, 1, &pMoniKer, NULL);
    if (FAILED(hr) || (hr == S_FALSE)) {
        ERR("Enum moniker returns a invalid value.\n");
        SAFE_RELEASE(pEnumMK);
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    IPropertyBag *pBag = NULL;
    hr = pMoniKer->lpVtbl->BindToStorage(pMoniKer, 0, 0,
                                         &IID_IPropertyBag,
                                         (void **)&pBag);
    if (FAILED(hr)) {
        ERR("Failed to bind to storage.\n");
        SAFE_RELEASE(pEnumMK);
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    } else {
        VARIANT var;
        var.vt = VT_BSTR;
        hr = pBag->lpVtbl->Read(pBag, L"FriendlyName", &var, NULL);
        if (hr == S_OK) {
            ret = 1;
            device_name = __wchar_to_char(var.bstrVal);
            INFO("Device name : %s\n", device_name);
            g_free(device_name);
            hr = pMoniKer->lpVtbl->BindToObject(pMoniKer, NULL, NULL,
                                                &IID_IBaseFilter,
                                                (void **)&pSrcFilter);
            if (FAILED(hr)) {
                ERR("Counldn't bind moniker to filter object!!\n");
                SysFreeString(var.bstrVal);
                SAFE_RELEASE(pBag);
                SAFE_RELEASE(pMoniKer);
                SAFE_RELEASE(pEnumMK);
                SAFE_RELEASE(pCreateDevEnum);
                SAFE_RELEASE(pCGB);
                SAFE_RELEASE(pGB);
                CoUninitialize();
                gettimeofday(&t2, NULL);
                ERR("Elapsed time : %lu.%06lu\n",
                                t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
                return ret;
            } else {
                pSrcFilter->lpVtbl->AddRef(pSrcFilter);
            }
            SysFreeString(var.bstrVal);
        }
        SAFE_RELEASE(pBag);
    }
    SAFE_RELEASE(pMoniKer);

    hr = pGB->lpVtbl->AddFilter(pGB, pSrcFilter, L"Video Capture");
    if (hr != S_OK && hr != S_FALSE) {
        ERR("Counldn't add Video Capture filter to our graph!\n");
        SAFE_RELEASE(pSrcFilter);
        SAFE_RELEASE(pEnumMK);
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = pCGB->lpVtbl->FindInterface(pCGB, &PIN_CATEGORY_CAPTURE, 0,
                                       pSrcFilter, &IID_IAMStreamConfig,
                                       (void **)&pSConfig);
    if (FAILED(hr)) {
        ERR("Failed to FindInterface method\n");
        SAFE_RELEASE(pSrcFilter);
        SAFE_RELEASE(pEnumMK);
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    hr = pSConfig->lpVtbl->GetNumberOfCapabilities(pSConfig, &iCount, &iSize);
    if (FAILED(hr)) {
        ERR("Failed to GetNumberOfCapabilities method\n");
        SAFE_RELEASE(pSConfig);
        SAFE_RELEASE(pSrcFilter);
        SAFE_RELEASE(pEnumMK);
        SAFE_RELEASE(pCreateDevEnum);
        SAFE_RELEASE(pCGB);
        SAFE_RELEASE(pGB);
        CoUninitialize();
        gettimeofday(&t2, NULL);
        ERR("Elapsed time : %lu.%06lu\n",
                        t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    if (iSize == sizeof(VIDEO_STREAM_CONFIG_CAPS)) {
        int iFormat = 0;
        for (iFormat = 0; iFormat < iCount; iFormat++) {
            VIDEO_STREAM_CONFIG_CAPS scc;
            AM_MEDIA_TYPE *pmtConfig;

            hr = pSConfig->lpVtbl->GetStreamCaps(pSConfig, iFormat, &pmtConfig,
                                                 (BYTE *)&scc);
            if (hr == S_OK) {
                if (IsEqualIID(&pmtConfig->formattype, &FORMAT_VideoInfo)) {
                    VIDEOINFOHEADER *pvi =
                                         (VIDEOINFOHEADER *)pmtConfig->pbFormat;
                    if (pvi->bmiHeader.biCompression == BI_RGB) {
                        INFO("RGB BitCount: %d, Frame size: %ux%u\n",
                                pvi->bmiHeader.biBitCount,
                                pvi->bmiHeader.biWidth,
                                pvi->bmiHeader.biHeight);
                    } else {
                        INFO("PixelFormat: %c%c%c%c, Frame size: %ux%u\n",
                            (char)(pvi->bmiHeader.biCompression),
                            (char)(pvi->bmiHeader.biCompression >> 8),
                            (char)(pvi->bmiHeader.biCompression >> 16),
                            (char)(pvi->bmiHeader.biCompression >> 24),
                            pvi->bmiHeader.biWidth,
                            pvi->bmiHeader.biHeight);
                    }
                }
                DeleteMediaType(pmtConfig);
            }
        }
    }

    hr = pGB->lpVtbl->RemoveFilter(pGB, pSrcFilter);
    if (FAILED(hr)) {
        ERR("Failed to remove source filer. 0x%x\n", hr);
    }

    SAFE_RELEASE(pSConfig);
    SAFE_RELEASE(pSrcFilter);
    SAFE_RELEASE(pCGB);
    SAFE_RELEASE(pGB);
    SAFE_RELEASE(pEnumMK);
    SAFE_RELEASE(pCreateDevEnum);
    CoUninitialize();
    gettimeofday(&t2, NULL);
    ERR("Elapsed time : %lu.%06lu\n",
                    t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);

    return ret;
}

static void backend_win_init(MaruCamState *state)
{
}

static void backend_win_reset(MaruCamState *state)
{
}

static void backend_win_release(MaruCamState *state)
{
}

static void backend_win_open(MaruCamState *state)
{
    HRESULT hr;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        ERR("CoInitailizeEx failure\n");
        ERR("Device open failed: HRESULT(0x%x)\n", hr);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = GraphBuilder_Init(backend);
    if (FAILED(hr)) {
        ERR("GraphBuilder_Init\n");
        ERR("Device open failed: HRESULT(0x%x)\n", hr);
        DisconnectPins(backend);
        RemoveFilters(backend);
        CloseInterfaces(backend);
        CoUninitialize();
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = BindSourceFilter(backend);
    if (FAILED(hr)) {
        ERR("BindSourceFilter\n");
        ERR("Device open failed: HRESULT(0x%x)\n", hr);
        DisconnectPins(backend);
        RemoveFilters(backend);
        CloseInterfaces(backend);
        CoUninitialize();
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = BindTargetFilter(backend);
    if (FAILED(hr)) {
        ERR("BindTargetFilter\n");
        ERR("Device open failed: HRESULT(0x%x)\n", hr);
        DisconnectPins(backend);
        RemoveFilters(backend);
        CloseInterfaces(backend);
        CoUninitialize();
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = ConnectFilters(backend);
    if (FAILED(hr)) {
        ERR("ConnectFilters\n");
        ERR("Device open failed: HRESULT(0x%x)\n", hr);
        DisconnectPins(backend);
        RemoveFilters(backend);
        CloseInterfaces(backend);
        CoUninitialize();
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    /* Set default values, TODO: can be smart? */
    backend->dst_height = support_frames[0].height;
    backend->dst_width = support_frames[0].width;
    backend->dst_fmt = support_fmts[0];
    hr = SetFormat(backend, backend->dst_width, backend->dst_height,
                   backend->dst_fmt);
    if (hr != S_OK) {
        ERR("failed to Set default values\n");
        ERR("Device open failed: HRESULT(0x%x)\n", hr);
        DisconnectPins(backend);
        RemoveFilters(backend);
        CloseInterfaces(backend);
        CoUninitialize();
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    INFO("Opened\n");
    return;
}

static void backend_win_close(MaruCamState *state)
{
    uint32_t ret;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    qemu_mutex_lock(&state->thread_mutex);
    ret = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    if (ret) {
        state->backend->stream_off(state);
    }

    if (backend->pGB) {
        DisconnectPins(backend);
        RemoveFilters(backend);
    }
    CloseInterfaces(backend);
    CoUninitialize();
    INFO("Closed\n");
}

static void backend_win_stream_on(MaruCamState *state)
{
    HRESULT hr;
    uint32_t pixfmt, width, height;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    backend->ready_count = 0;
    width = backend->dst_width;
    height = backend->dst_height;
    pixfmt = backend->dst_fmt;
    state->buf_size = get_sizeimage(pixfmt, width, height);

    INFO("Pixfmt(%c%c%c%c), W:H(%d:%d), buf size(%u)\n",
         (char)(pixfmt), (char)(pixfmt >> 8),
         (char)(pixfmt >> 16), (char)(pixfmt >> 24),
         width, height, state->buf_size);
    INFO("Starting preview\n");

    assert(backend->pCallback != NULL);
    hr = ((HWCInPin *)backend->pInPin)->SetGrabCb(backend->pInPin,
                                                  backend->pCallback);
    if (FAILED(hr)) {
        ERR("Failed to set IGrabCallback interface.\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    if (backend->buf) {
        g_free(backend->buf);
        backend->buf = NULL;
    }
    backend->buf = (void *)g_malloc0(state->buf_size);
    if (backend->buf == NULL) {
        state->io_ptr->err_code = ENOMEM;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = backend->pMC->lpVtbl->Run(backend->pMC);
    if (FAILED(hr)) {
        ERR("Failed to run media control. hr=0x%x\n", hr);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    qemu_mutex_lock(&state->thread_mutex);
    state->streamon = 1;
    qemu_mutex_unlock(&state->thread_mutex);

    INFO("Streaming on ......\n");
}

static void backend_win_stream_off(MaruCamState *state)
{
    HRESULT hr;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    INFO("...... Streaming off\n");
    qemu_mutex_lock(&state->thread_mutex);
    state->streamon = 0;
    qemu_mutex_unlock(&state->thread_mutex);

    hr = ((HWCInPin *)backend->pInPin)->SetGrabCb(backend->pInPin, NULL);
    if (FAILED(hr)) {
        ERR("Failed to set IGrabCallback interface.\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = backend->pMC->lpVtbl->Stop(backend->pMC);
    if (FAILED(hr)) {
        ERR("Failed to stop media control.\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    if (backend->buf) {
        g_free(backend->buf);
        backend->buf = NULL;
    }
    state->buf_size = 0;

    INFO("Stopping preview\n");
}

static void backend_win_s_parm(MaruCamState *state)
{
    /* We use default FPS of the webcam */
}

static void backend_win_g_parm(MaruCamState *state)
{
    struct v4l2_captureparm *cp = (struct v4l2_captureparm *)state->io_ptr->data;
    /* We use default FPS of the webcam
     * return a fixed value on guest ini file (1/30).
     */
    cp->capability = V4L2_CAP_TIMEPERFRAME;
    cp->timeperframe.numerator = 1;
    cp->timeperframe.denominator = 30;
}

static void backend_win_s_fmt(MaruCamState *state)
{
    uint32_t pidx, fidx;
    struct v4l2_format *f = (struct v4l2_format *)state->io_ptr->data;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    for (fidx = 0; fidx < ARRAY_SIZE(support_frames); fidx++) {
        if ((support_frames[fidx].width == f->fmt.pix.width) &&
            (support_frames[fidx].height == f->fmt.pix.height)) {
            break;
        }
    }
    if (fidx == ARRAY_SIZE(support_frames)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    for (pidx = 0; pidx < ARRAY_SIZE(support_fmts); pidx++) {
        if (support_fmts[pidx] == f->fmt.pix.pixelformat) {
            break;
        }
    }
    if (pidx == ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    if ((backend->dst_width != f->fmt.pix.width) &&
        (backend->dst_height != f->fmt.pix.height)) {
        HRESULT hr = SetFormat(backend, f->fmt.pix.width, f->fmt.pix.height,
                               f->fmt.pix.pixelformat);
        if (FAILED(hr)) {
            state->io_ptr->err_code = EINVAL;
            state->io_ptr->ret_val = -1;
            return;
        }
    }

    f->fmt.pix.width = backend->dst_width = support_frames[fidx].width;
    f->fmt.pix.height = backend->dst_height = support_frames[fidx].height;
    f->fmt.pix.pixelformat = backend->dst_fmt = support_fmts[pidx];

    f->fmt.pix.field = V4L2_FIELD_NONE;
    f->fmt.pix.bytesperline = get_bytesperline(backend->dst_fmt,
                                               backend->dst_width);
    f->fmt.pix.sizeimage = get_sizeimage(backend->dst_fmt,
                                         backend->dst_width,
                                         backend->dst_height);
    f->fmt.pix.colorspace = 0;
    f->fmt.pix.priv = 0;

    TRACE("Set the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->fmt.pix.width, f->fmt.pix.height,
          f->fmt.pix.pixelformat, f->fmt.pix.bytesperline,
          f->fmt.pix.sizeimage, f->fmt.pix.colorspace);
}

static void backend_win_g_fmt(MaruCamState *state)
{
    struct v4l2_format *f = (struct v4l2_format *)state->io_ptr->data;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    f->fmt.pix.width = backend->dst_width;
    f->fmt.pix.height = backend->dst_height;
    f->fmt.pix.pixelformat = backend->dst_fmt;
    f->fmt.pix.field = V4L2_FIELD_NONE;
    f->fmt.pix.bytesperline = get_bytesperline(backend->dst_fmt,
                                               backend->dst_width);
    f->fmt.pix.sizeimage = get_sizeimage(backend->dst_fmt,
                                         backend->dst_width,
                                         backend->dst_height);
    f->fmt.pix.colorspace = 0;
    f->fmt.pix.priv = 0;

    TRACE("Get the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->fmt.pix.width, f->fmt.pix.height,
          f->fmt.pix.pixelformat, f->fmt.pix.bytesperline,
          f->fmt.pix.sizeimage, f->fmt.pix.colorspace);
}

static void backend_win_try_fmt(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_format *f = (struct v4l2_format *)state->io_ptr->data;

    for (i = 0; i < ARRAY_SIZE(support_frames); i++) {
        if ((support_frames[i].width == f->fmt.pix.width) &&
                (support_frames[i].height == f->fmt.pix.height)) {
            break;
        }
    }
    if (i == ARRAY_SIZE(support_frames)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == f->fmt.pix.pixelformat) {
            break;
        }
    }
    if (i == ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    f->fmt.pix.field = V4L2_FIELD_NONE;
    f->fmt.pix.bytesperline = get_bytesperline(f->fmt.pix.pixelformat,
                                               f->fmt.pix.width);
    f->fmt.pix.sizeimage = get_sizeimage(f->fmt.pix.pixelformat,
                                         f->fmt.pix.width,
                                         f->fmt.pix.height);
    f->fmt.pix.colorspace = 0;
    f->fmt.pix.priv = 0;

    TRACE("Check the format: w:h(%dx%d), pix_fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->fmt.pix.width, f->fmt.pix.height,
          f->fmt.pix.pixelformat, f->fmt.pix.bytesperline,
          f->fmt.pix.sizeimage, f->fmt.pix.colorspace);
}

static void backend_win_enum_fmt(MaruCamState *state)
{
    struct v4l2_fmtdesc *f = (struct v4l2_fmtdesc *)state->io_ptr->data;

    if (f->index >= ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    f->flags = 0; /* flags = NONE */
    f->pixelformat = support_fmts[f->index];

    /* set description */
    switch (support_fmts[f->index]) {
    case V4L2_PIX_FMT_YUYV:
        pstrcpy((char *)f->description, sizeof(f->description), "YUYV");
        break;
    case V4L2_PIX_FMT_YUV420:
        pstrcpy((char *)f->description, sizeof(f->description), "YU12");
        break;
    case V4L2_PIX_FMT_YVU420:
        pstrcpy((char *)f->description, sizeof(f->description), "YV12");
        break;
    default:
        ERR("Invalid fixel format\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        break;
    }
}

static void backend_win_query_ctrl(MaruCamState *state)
{
    HRESULT hr;
    uint32_t i;
    long property, min, max, step, def_val, set_val;
    struct v4l2_queryctrl *qc = (struct v4l2_queryctrl *)state->io_ptr->data;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    /* NOTICE: Tizen MMFW hardcoded for control name
               Do Not Modified the name
    */
    switch (qc->id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("Query : BRIGHTNESS\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "brightness");
        i = 0;
        property = VideoProcAmp_Brightness;
        break;
    case V4L2_CID_CONTRAST:
        TRACE("Query : CONTRAST\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "contrast");
        i = 1;
        property = VideoProcAmp_Contrast;
        break;
    case V4L2_CID_SATURATION:
        TRACE("Query : SATURATION\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "saturation");
        i = 2;
        property = VideoProcAmp_Saturation;
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("Query : SHARPNESS\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "sharpness");
        i = 3;
        property = VideoProcAmp_Sharpness;
        break;
    default:
        ERR("Invalid control ID\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    hr = QueryVideoProcAmp(backend, property, &min, &max, &step, &def_val);
    if (FAILED(hr)) {
        ERR("Failed to query video controls: HRESULT(0x%x)\n", hr);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    } else {
        ctrl_tbl[i].hit = 1;
        ctrl_tbl[i].min = min;
        ctrl_tbl[i].max = max;
        ctrl_tbl[i].step = step;
        ctrl_tbl[i].init_val = def_val;

        if ((ctrl_tbl[i].min + ctrl_tbl[i].max) == 0) {
            set_val = 0;
        } else {
            set_val = (ctrl_tbl[i].min + ctrl_tbl[i].max) / 2;
        }
        hr = SetVideoProcAmp(backend, property, set_val);
        if (FAILED(hr)) {
            ERR("Failed to set video control value when query controls: "
                "HRESULT(0x%x)\n", hr);
            state->io_ptr->err_code = EINVAL;
            state->io_ptr->ret_val = -1;
            return;
        }
        INFO("Query Control: id(0x%x), name(%s), "
             "min(%l), max(%l), step(%l), "
             "def_value(%l), set_value(%l)\n",
             qc->id, qc->name, min, max,
             step, def_val, set_val);
    }

    /* set fixed values by FW configuration file */
    qc->minimum = MARUCAM_CTRL_VALUE_MIN;    /* minimum */
    qc->maximum = MARUCAM_CTRL_VALUE_MAX;    /* maximum */
    qc->step = MARUCAM_CTRL_VALUE_STEP;   /* step */
    qc->default_value = MARUCAM_CTRL_VALUE_MID;    /* default_value */
    qc->flags = V4L2_CTRL_FLAG_SLIDER;
}

static void backend_win_s_ctrl(MaruCamState *state)
{
    HRESULT hr;
    uint32_t i;
    long property, set_val;
    struct v4l2_control *ctrl = (struct v4l2_control *)state->io_ptr->data;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    switch (ctrl->id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("%d is set to the value of the BRIGHTNESS\n", ctrl->value);
        i = 0;
        property = VideoProcAmp_Brightness;
        break;
    case V4L2_CID_CONTRAST:
        TRACE("%d is set to the value of the CONTRAST\n", ctrl->value);
        i = 1;
        property = VideoProcAmp_Contrast;
        break;
    case V4L2_CID_SATURATION:
        TRACE("%d is set to the value of the SATURATION\n", ctrl->value);
        i = 2;
        property = VideoProcAmp_Saturation;
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("%d is set to the value of the SHARPNESS\n", ctrl->value);
        i = 3;
        property = VideoProcAmp_Sharpness;
        break;
    default:
        ERR("Our emulator does not support this control: 0x%x\n", ctrl->id);
        state->io_ptr->err_code= EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    set_val = value_convert_from_guest(ctrl_tbl[i].min,
            ctrl_tbl[i].max, (long)ctrl->value);
    hr = SetVideoProcAmp(backend, property, set_val);
    if (FAILED(hr)) {
        ERR("Failed to set video control value: HRESULT(0x%x)\n", hr);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
}

static void backend_win_g_ctrl(MaruCamState *state)
{
    HRESULT hr;
    uint32_t i;
    long property, get_val;
    struct v4l2_control *ctrl = (struct v4l2_control *)state->io_ptr->data;
    MCBackendWin *backend = (MCBackendWin *)(state->backend);

    switch (ctrl->id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("To get a value of the BRIGHTNESS\n");
        i = 0;
        property = VideoProcAmp_Brightness;
        break;
    case V4L2_CID_CONTRAST:
        TRACE("To get a value of the CONTRAST\n");
        i = 1;
        property = VideoProcAmp_Contrast;
        break;
    case V4L2_CID_SATURATION:
        TRACE("To get a value of the SATURATION\n");
        i = 2;
        property = VideoProcAmp_Saturation;
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("To get a value of the SHARPNESS\n");
        i = 3;
        property = VideoProcAmp_Sharpness;
        break;
    default:
        ERR("Our emulator does not support this control: 0x%x\n", ctrl->id);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    hr = GetVideoProcAmp(backend, property, &get_val);
    if (FAILED(hr)) {
        ERR("Failed to get video control value: HRESULT(0x%x)\n", hr);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    ctrl->value = (uint32_t)value_convert_to_guest(ctrl_tbl[i].min,
                    ctrl_tbl[i].max, get_val);
    TRACE("Value: %u\n", ctrl->value);
}

static void backend_win_enum_fsizes(MaruCamState *state)
{
    struct v4l2_frmsizeenum *fsize = (struct v4l2_frmsizeenum *)state->io_ptr->data;
    uint32_t i;

    if (fsize->index >= ARRAY_SIZE(support_frames)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == fsize->pixel_format) {
            break;
        }
    }

    if (i == ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    fsize->type = V4L2_FRMSIZE_TYPE_DISCRETE;
    fsize->discrete.width = support_frames[fsize->index].width;
    fsize->discrete.height = support_frames[fsize->index].height;
}

static void backend_win_enum_fintv(MaruCamState *state)
{
    struct v4l2_frmivalenum *fival = (struct v4l2_frmivalenum *)state->io_ptr->data;

    /* switch by index) */
    switch (fival->index) {
    case 0:
        /* we only use 1/30 frame interval */
        fival->type = V4L2_FRMIVAL_TYPE_DISCRETE;
        fival->discrete.numerator = 1;
        fival->discrete.denominator = 30;
        break;
    default:
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
}

MaruCamBackend *marucam_backend_create(MaruCamState *state)
{
    MCBackendWin *backend_win;

    backend_win = g_new0(MCBackendWin, 1);

    backend_win->base.state               = state;
    backend_win->base.init                = backend_win_init;
    backend_win->base.reset               = backend_win_reset;
    backend_win->base.release             = backend_win_release;
    backend_win->base.open                = backend_win_open;
    backend_win->base.close               = backend_win_close;
    backend_win->base.stream_on           = backend_win_stream_on;
    backend_win->base.stream_off          = backend_win_stream_off;
    backend_win->base.enum_fmt            = backend_win_enum_fmt;
    backend_win->base.try_fmt             = backend_win_try_fmt;
    backend_win->base.s_fmt               = backend_win_s_fmt;
    backend_win->base.g_fmt               = backend_win_g_fmt;
    backend_win->base.s_parm              = backend_win_s_parm;
    backend_win->base.g_parm              = backend_win_g_parm;
    backend_win->base.query_ctrl          = backend_win_query_ctrl;
    backend_win->base.s_ctrl              = backend_win_s_ctrl;
    backend_win->base.g_ctrl              = backend_win_g_ctrl;
    backend_win->base.enum_framesizes     = backend_win_enum_fsizes;
    backend_win->base.enum_frameintervals = backend_win_enum_fintv;

    return &backend_win->base;
}
