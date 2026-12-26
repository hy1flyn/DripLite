file(READ "${HTML}" OPENDRIP_CONTROL_HTML)
file(READ "${ADAPTER}" control_adapter)
string(REPLACE "<script src=\"official-adapter.js\"></script>" "<script>\n${control_adapter}\n</script>"
    OPENDRIP_CONTROL_HTML "${OPENDRIP_CONTROL_HTML}")
if(DEFINED I18N AND EXISTS "${I18N}")
    file(READ "${I18N}" control_i18n)
    string(REPLACE "</body>" "<script>\n${control_i18n}\n</script>\n</body>"
        OPENDRIP_CONTROL_HTML "${OPENDRIP_CONTROL_HTML}")
endif()
configure_file("${TEMPLATE}" "${OUTPUT}" @ONLY)
