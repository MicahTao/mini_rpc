#include "rocket/common/config.h"
#include "tinyxml.h"

namespace rocket {

static Config* g_config = NULL;

Config* Config::GetGlobalConfig() {
    return g_config;
}

void Config::SetGlobalConfig(const char * xmlfile) {
    if (!g_config) {
        g_config = new Config(xmlfile);
    }
}

Config::Config(const char * xmlfile) {
  TiXmlDocument* xml_document = new TiXmlDocument();

  bool rt = xml_document->LoadFile(xmlfile);
  if (!rt) {
    printf("start rocket server error, failed to read config file %s, error info[%s] \n", xmlfile, xml_document->ErrorDesc());
    exit(1);
  }

  TiXmlElement* root_node = xml_document->FirstChildElement("root");
  if (!root_node) {
    printf("start rocket server error, failed to read node [%s] \n", "root");
    exit(1);
  }

  TiXmlElement* log_node = root_node->FirstChildElement("log");
  if (!log_node) {
    printf("start rocket server error, failed to read node [%s] \n", "log");
    exit(1);
  }

  TiXmlElement* log_level_node = log_node->FirstChildElement("log_level");
  if (!log_level_node || !log_level_node->GetText()) {
    printf("start rocket server error, failed to read node [%s] \n", "log_level");
    exit(1);
  }
  std::string log_level_str = std::string(log_level_node->GetText());

  m_log_level = log_level_str;
}

}