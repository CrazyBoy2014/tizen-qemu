system_ss.add(files(
    'net_helper.c',
    'osutil.c',
    'ui_operations.c',
    'extra_pkgs_install.c',
    'hds.c',
    'device_hotplug.c',
    'new_debug_ch.c'
))

if host_os == 'linux'
  system_ss.add(files(
    'osutil-linux.c',
  ))
elif host_os == 'darwin'
  system_ss.add(files(
    'osutil-darwin.c',
  ))
elif host_os == 'windows'
  system_ss.add(files(
    'osutil-win32.c',
  ))
endif
