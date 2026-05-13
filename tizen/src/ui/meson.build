# Generate build_info.h at build time with Package Version and Build Date
pkginfo_manifest = meson.source_root() + '/package/pkginfo.manifest'

# Read package version from pkginfo.manifest (line starting with "Version:")
pkg_version_cmd = run_command('sh', '-c',
    'grep "^Version:" "' + pkginfo_manifest + '" | head -1 | sed "s/Version:[[:space:]]*//"',
    check: false)
if pkg_version_cmd.returncode() == 0 and pkg_version_cmd.stdout().strip() != ''
    pkg_version = pkg_version_cmd.stdout().strip()
else
    pkg_version = 'Unknown'
endif

# Get build date
build_date_cmd = run_command('date', '+%Y-%m-%d %H:%M:%S %Z', check: false)
if build_date_cmd.returncode() == 0
    build_date = build_date_cmd.stdout().strip()
else
    build_date = 'Unknown'
endif

build_info_h = configure_file(
    input: 'build_info.h.in',
    output: 'build_info.h',
    configuration: {
        'PKGINFO_VERSION': pkg_version,
        'BUILD_DATE': build_date,
    }
)

system_ss.add(
    files(
        'controller.c',
        'controller_buttons.c',
        'controller_window.c',
        'ecp_launch.c',
        'context_menu.c',
        'detailed_info.c',
        'about_window.c',
        'screenshot.c',
        'shell_launch.c',
        'ui_common.c',
        'sdl2_tizen_events.c',
        'xml_parser.c'
    ),
    build_info_h
)
