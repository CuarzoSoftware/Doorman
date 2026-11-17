project(
    'cz-doorman',
    'c', 'cpp',
    version : '0.1.0',
    meson_version: '>= 0.60.0',
    default_options: [
        'warning_level=2',
        'cpp_std=c++20',
    ]
)

cz_core_dep         = dependency('cz-core', fallback:['cz-core', 'cz_core_dep'])
cz_skia_dep         = dependency('cz-skia', fallback:['cz-skia', 'cz_skia_dep'], include_type: 'system')
cz_ream_dep         = dependency('cz-ream', fallback:['cz-ream', 'cz_ream_dep'])
cz_kay_dep          = dependency('cz-kay', fallback:['cz-kay', 'cz_kay_dep'])
cz_marco_dep        = dependency('cz-marco', fallback:['cz-marco', 'cz_marco_dep'])
cz_xdgkit_dep       = dependency('cz-xdgkit', fallback:['cz-xdgkit', 'cz_xdgkit_dep'])
cz_asset_broker_dep = dependency('cz-asset-broker', fallback:['cz-asset-broker', 'cz_asset_broker_dep'])
pam_dep             = dependency('pam', required: false)

if not pam_dep.found()
    pam_dep = meson.get_compiler('cpp').find_library('pam', has_headers: ['security/pam_appl.h'], required: false)
endif

common_sources = run_command('find', './src/Common', '-type', 'f', '-name', '*.cpp', check : false).stdout().strip().split('\n')
lock_sources   = run_command('find', './src/Lock', '-type', 'f', '-name', '*.cpp', check : false).stdout().strip().split('\n')

if pam_dep.found()
    # The lock screen
    executable(
        'cz-doorman-lock',
        sources : common_sources + lock_sources,
        include_directories: ['./src'],
        dependencies : [
            cz_core_dep,
            cz_skia_dep,
            cz_ream_dep,
            cz_kay_dep,
            cz_marco_dep,
            cz_xdgkit_dep,
            cz_asset_broker_dep,
            pam_dep
        ],
        install : true)

    # PAM service (without it, the "login" one is used)
    install_data('data/pam.d/cz-doorman', install_dir : get_option('sysconfdir') / 'pam.d')
else
    warning('PAM (pam-devel) not found: cz-doorman-lock won\'t be built')
endif
