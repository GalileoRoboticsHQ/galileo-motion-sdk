#pragma once
#include <cstdint>
#include <iostream>
#include <string>
#include <tuple>

namespace hermesmm
{
  /**
   * @brief hermesmm version struct
  **/
  struct SVersion
  {
    const int major; //!< major version number
    const int minor; //!< minor version number
    const int patch; //!< patch version number
  };

  /**
   * @brief Optional compile time information associated with a given topic
   *        (necessary for reflection / runtime type checking)
  **/
  struct SDataTypeInformation
  {
    std::string name;          //!< name of the datatype
    std::string encoding;      //!< encoding of the datatype (e.g. protobuf, flatbuffers, capnproto)
    std::string descriptor;    //!< descriptor information of the datatype (necessary for reflection)

    //!< @cond
    bool operator==(const SDataTypeInformation& other) const
    {
      return name == other.name && encoding == other.encoding && descriptor == other.descriptor;
    }

    bool operator!=(const SDataTypeInformation& other) const
    {
      return !(*this == other);
    }

    bool operator<(const SDataTypeInformation& rhs) const
    {
        return std::tie(name, encoding, descriptor) < std::tie(rhs.name, rhs.encoding, rhs.descriptor);
    }

    void clear()
    {
      name.clear();
      encoding.clear();
      descriptor.clear();
    }
    //!< @endcond
  };

  using EntityIdT = uint64_t;

  struct SEntityId
  {
    EntityIdT    entity_id  = 0;    // unique id within that process (it should already be unique within the whole system)
    int32_t      process_id = 0;    // process id which produced the sample
    std::string  host_name;         // host which produced the sample

    bool operator==(const SEntityId& other) const {
      return entity_id == other.entity_id;
    }

    bool operator<(const SEntityId& other) const
    {
      return entity_id < other.entity_id;
    }
  };

  // Overload the << operator for SEntityId
  inline std::ostream& operator<<(std::ostream& os, const SEntityId& id)
  {
    os << "SEntityId(entity_id: " << id.entity_id
      << ", process_id: " << id.process_id
      << ", host_name: " << id.host_name << ")";
    return os;
  }
}

namespace std
{
  template<>
  class hash<hermesmm::SDataTypeInformation> {
  public:
    size_t operator()(const hermesmm::SDataTypeInformation& datatype_info) const
    {
      const std::size_t h1 = std::hash<std::string>{}(datatype_info.name);
      const std::size_t h2 = std::hash<std::string>{}(datatype_info.encoding);
      const std::size_t h3 = std::hash<std::string>{}(datatype_info.descriptor);
      return h1 ^ (h2 << 1) ^ (h3 << 2); // basic combination
    }
  };
}
