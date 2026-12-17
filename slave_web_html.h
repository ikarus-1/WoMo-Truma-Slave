// ===================================================================================
// Slave_Web_HTML.h - Rev. 02.01.00                                                ===  
// by ikarus-1, alias P.Reinhardt                                                  ===
// ===================================================================================
#ifndef SLAVE_WEB_HTML_H
#define SLAVE_WEB_HTML_H

#include <string>
#include "slave_web_part1.h"
#include "slave_web_part2.h"
#include "slave_web_part3.h"
#include "slave_web_part4.h"

inline std::string build_slave_index_html() {
    std::string html;
    html.reserve(sizeof(SLAVE_HTML_PART1) + sizeof(SLAVE_HTML_PART2) +
                 sizeof(SLAVE_HTML_PART3) + sizeof(SLAVE_HTML_PART4));
    html += SLAVE_HTML_PART1;
    html += SLAVE_HTML_PART2;
    html += SLAVE_HTML_PART3;
    html += SLAVE_HTML_PART4;
    return html;
}

#endif // SLAVE_WEB_HTML_H

