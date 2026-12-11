#ifndef GZ_RFID_SYSTEM__RFID_READER_HH_
#define GZ_RFID_SYSTEM__RFID_READER_HH_

#include <memory>
#include <gz/sim/System.hh>

namespace gz_rfid_system
{
  class RfidReader :
    public gz::sim::System,
    public gz::sim::ISystemConfigure,
    public gz::sim::ISystemPostUpdate,
    public gz::sim::ISystemReset
  {
    public: RfidReader();
    public: ~RfidReader() override;

    public: void Configure(const gz::sim::Entity &_entity,
                           const std::shared_ptr<const sdf::Element> &_sdf,
                           gz::sim::EntityComponentManager &_ecm,
                           gz::sim::EventManager &_eventMgr) override;

    public: void PostUpdate(const gz::sim::UpdateInfo &_info,
                            const gz::sim::EntityComponentManager &_ecm) override;

    public: void Reset(const gz::sim::UpdateInfo &_info,
                       gz::sim::EntityComponentManager &_ecm) override;

    private: class Implementation;
    private: std::unique_ptr<Implementation> dataPtr;
  };
}  // namespace gz_rfid_system

#endif  // GZ_RFID_SYSTEM__RFID_READER_HH_