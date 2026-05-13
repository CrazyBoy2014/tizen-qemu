system_ss.add(files(
  'maru_brightness.c',
  'maru_camera.c',
  'maru_camera_convert.c',
  'maru_camera_virtual.c',
  'maru_camera_swimage.c',
))

if host_os == 'linux'
  system_ss.add(files(
    'maru_camera_linux.c',
  ))
  v4l2_lib = cc.find_library('v4l2', required: true)
  if v4l2_lib.found()
    system_ss.add(v4l2_lib)
  endif
endif

if host_os == 'darwin'
  system_ss.add(files(
    'maru_camera_darwin.m',
  ))
endif

if host_os == 'windows'
  system_ss.add(files(
    'maru_camera_win32.c',
  ))
  # DirectShow GUIDs (CLSID_VideoInputDeviceCategory, IID_ICreateDevEnum, etc.)
  strmiids_lib = cc.find_library('strmiids', required: true)
  if strmiids_lib.found()
    system_ss.add(strmiids_lib)
  endif
  # COM library
  ole32_lib = cc.find_library('ole32', required: true)
  if ole32_lib.found()
    system_ss.add(ole32_lib)
  endif
endif

# Brillcodec (codec-pci) device
system_ss.add(files(
  'maru_brillcodec.c',
  'maru_brillcodec_device.c',
))

if host_os == 'linux'
  system_ss.add(files(
    'maru_brillcodec_vaapi.c',
  ))
endif

# libav libraries for brillcodec
libavformat = dependency('libavformat', required: true)
libavcodec = dependency('libavcodec', required: true)
libavutil = dependency('libavutil', required: true)
libavresample = dependency('libavresample', required: true)
libswscale = dependency('libswscale', required: true)
system_ss.add(libavformat, libavcodec, libavutil, libavresample, libswscale)
