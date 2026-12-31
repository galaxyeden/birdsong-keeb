# birdsong keeb firmware
# cmake configuration for sysbuild
#
# Copyright (c) 2027 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

if(DEFINED BIRDSONG_PUBLIC_KEYS)
  string(REPLACE "," ";" BIRDSONG_PUBLIC_KEYS "${BIRDSONG_PUBLIC_KEYS}")
else()
  set(BIRDSONG_PUBLIC_KEYS
    ${APP_DIR}/snippets/birdsong_booploader/birdsong-pub.pem
    ${APP_DIR}/snippets/birdsong_booploader/mint-dev-pub.pem
  )
endif() # (DEFINED BIRDSONG_PUBLIC_KEYS)

set(resolved_pubkeys "")

foreach(pubkey IN LISTS BIRDSONG_PUBLIC_KEYS)
  string(STRIP "${pubkey}" pubkey)
  if(pubkey STREQUAL "")
    continue()
  endif() # (pubkey STREQUAL "")
  get_filename_component(pubkey "${pubkey}" ABSOLUTE BASE_DIR "${APP_DIR}")
  if(NOT EXISTS "${pubkey}")
    message(FATAL_ERROR "image verification public key not found: ${pubkey}")
  endif() # (NOT EXISTS "${pubkey}")
  list(APPEND resolved_pubkeys "${pubkey}")
endforeach() # (pubkey IN LISTS BIRDSONG_PUBLIC_KEYS)

set(BIRDSONG_PUBLIC_KEYS ${resolved_pubkeys})

if(SB_CONFIG_BOOTLOADER_MCUBOOT)
  set(signing_key "${SB_CONFIG_BOOT_SIGNATURE_KEY_FILE}")
  
  if(signing_key STREQUAL "" OR signing_key MATCHES ",")
    message(FATAL_ERROR "invalid/missing private key set in SB_CONFIG_BOOT_SIGNATURE_KEY_FILE")
  endif() # (signing_key STREQUAL "" OR signing_key MATCHES ",")

  # check if the signed app will be trusted by mcuboot

  set(imgtool ${PYTHON_EXECUTABLE} ${ZEPHYR_MCUBOOT_MODULE_DIR}/scripts/imgtool.py)

  execute_process(
    COMMAND ${imgtool} getpubhash -k ${signing_key}
    OUTPUT_VARIABLE signing_hash
    RESULT_VARIABLE ret
  )

  if(ret)
    message(FATAL_ERROR "failed to read signing key: ${signing_key}")
  endif() # (ret)
  
  set(key_trusted FALSE)

  # checks to see if the private key matches one of the birdsong public keys the birdsong
  # core team has – if it doesn't, then mcuboot will store the corresponding public key
  # _instead_ of the birdsong public keys – this means an mcuboot build with your private
  # key will _only_ boot builds with your private key! the key needs to be an RSA-3072
  # key in PEM format
  foreach(pubkey ${BIRDSONG_PUBLIC_KEYS})
      execute_process(
      COMMAND ${imgtool} getpubhash -k ${pubkey}
      OUTPUT_VARIABLE pubkey_hash
      RESULT_VARIABLE ret
    )
    if(ret)
      message(FATAL_ERROR "hash of ${pubkey} failed")
    endif() # (ret)
    if(pubkey_hash STREQUAL signing_hash)
      set(key_trusted TRUE)
    endif() # (pubkey_hash STREQUAL signing_hash)
  endforeach() # (pubkey ${BIRDSONG_PUBLIC_KEYS})

  if(NOT key_trusted)
    message("${signing_key} doesn't match a birdsong public key, building mcuboot with ${signing_key} instead")
    set(BIRDSONG_PUBLIC_KEYS "${SB_CONFIG_BOOT_SIGNATURE_KEY_FILE}")
  endif() # (NOT key_trusted)

  list(JOIN BIRDSONG_PUBLIC_KEYS "," trusted_csv)
  set_config_string(mcuboot CONFIG_BOOT_SIGNATURE_KEY_FILE "${trusted_csv}")
endif() # (SB_CONFIG_BOOTLOADER_MCUBOOT)
