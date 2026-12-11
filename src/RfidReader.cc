#include "gz_rfid_system/RfidReader.hh"

#include <atomic>
#include <chrono>
#include <string>

#include <gz/common/Console.hh>
#include <gz/msgs/double.pb.h>
#include <gz/msgs/stringmsg.pb.h>
#include <gz/plugin/Register.hh>
#include <gz/sim/Model.hh>
#include <gz/sim/Util.hh>
#include <gz/sim/components/Model.hh>
#include <gz/sim/components/Name.hh>
#include <gz/sim/components/Pose.hh>
#include <gz/transport/Node.hh>

using namespace gz_rfid_system;

class RfidReader::Implementation
{
  public: void OnRangeUpdate(const gz::msgs::Double &_msg)
  {
    if (_msg.data() >= 0.0)
    {
      this->maxRange.store(_msg.data());
      gzmsg << "[RfidReader] Detection range updated to: "
            << _msg.data() << " m" << std::endl;
    }
    else
    {
      gzwarn << "[RfidReader] Ignored negative range value: "
             << _msg.data() << std::endl;
    }
  }

  public: gz::sim::Entity readerEntity{gz::sim::kNullEntity};
  public: std::string tagPrefix{"rfid_tag_"};
  public: std::atomic<double> maxRange{2.0};
  public: std::chrono::steady_clock::duration updatePeriod{std::chrono::milliseconds(100)};
  public: std::chrono::steady_clock::duration lastUpdateTime{0};

  public: gz::transport::Node node;
  public: gz::transport::Node::Publisher detectionPub;
};

RfidReader::RfidReader()
  : dataPtr(std::make_unique<Implementation>())
{
}

RfidReader::~RfidReader() = default;

void RfidReader::Configure(const gz::sim::Entity &_entity,
                           const std::shared_ptr<const sdf::Element> &_sdf,
                           gz::sim::EntityComponentManager &/*_ecm*/,
                           gz::sim::EventManager &/*_eventMgr*/)
{
  this->dataPtr->readerEntity = _entity;

  std::string pubTopic = "/rfid/detections";
  std::string rangeTopic = "/rfid/set_range";
  double updateRate = 10.0;

  if (_sdf->HasElement("topic"))
    pubTopic = _sdf->Get<std::string>("topic");

  if (_sdf->HasElement("range_topic"))
    rangeTopic = _sdf->Get<std::string>("range_topic");

  if (_sdf->HasElement("tag_prefix"))
    this->dataPtr->tagPrefix = _sdf->Get<std::string>("tag_prefix");

  if (_sdf->HasElement("max_range"))
    this->dataPtr->maxRange.store(_sdf->Get<double>("max_range"));

  if (_sdf->HasElement("update_rate"))
  {
    updateRate = _sdf->Get<double>("update_rate");
    if (updateRate > 0.0)
    {
      auto periodSec = std::chrono::duration<double>(1.0 / updateRate);
      this->dataPtr->updatePeriod =
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(periodSec);
    }
  }

  this->dataPtr->detectionPub =
    this->dataPtr->node.Advertise<gz::msgs::StringMsg>(pubTopic);

  this->dataPtr->node.Subscribe(
    rangeTopic, &Implementation::OnRangeUpdate, this->dataPtr.get());

  gzmsg << "[RfidReader] Initialized on entity [" << _entity
        << "] | Prefix: '" << this->dataPtr->tagPrefix
        << "' | Range: " << this->dataPtr->maxRange.load() << " m"
        << " | Pub: " << pubTopic
        << " | Range Sub: " << rangeTopic << std::endl;
}

void RfidReader::PostUpdate(const gz::sim::UpdateInfo &_info,
                            const gz::sim::EntityComponentManager &_ecm)
{
  if (_info.paused)
    return;

  // Throttle execution to configured update_rate
  if ((_info.simTime - this->dataPtr->lastUpdateTime) < this->dataPtr->updatePeriod)
    return;

  this->dataPtr->lastUpdateTime = _info.simTime;

  // Compute global world pose of the reader (supports links or models)
  const gz::math::Pose3d readerPose =
    gz::sim::worldPose(this->dataPtr->readerEntity, _ecm);
  const double currentMaxRange = this->dataPtr->maxRange.load();

  // Query all named model entities in the simulation
  _ecm.Each<gz::sim::components::Model, gz::sim::components::Name>(
    [&](const gz::sim::Entity &_entity,
        const gz::sim::components::Model *,
        const gz::sim::components::Name *_name) -> bool
    {
      if (_entity == this->dataPtr->readerEntity)
        return true;

      const std::string &modelName = _name->Data();
      if (modelName.rfind(this->dataPtr->tagPrefix, 0) == 0)
      {
        const gz::math::Pose3d tagPose = gz::sim::worldPose(_entity, _ecm);
        const double distance = readerPose.Pos().Distance(tagPose.Pos());

        if (distance <= currentMaxRange)
        {
          // Strip prefix to extract the intended tag ID payload
          const std::string tagPayload =
            modelName.substr(this->dataPtr->tagPrefix.size());

          gz::msgs::StringMsg msg;
          msg.set_data(tagPayload);
          this->dataPtr->detectionPub.Publish(msg);
        }
      }
      return true;
    });
}

void RfidReader::Reset(const gz::sim::UpdateInfo &/*_info*/,
                       gz::sim::EntityComponentManager &/*_ecm*/)
{
  this->dataPtr->lastUpdateTime = std::chrono::steady_clock::duration::zero();
}

GZ_ADD_PLUGIN(
  gz_rfid_system::RfidReader,
  gz::sim::System,
  gz_rfid_system::RfidReader::ISystemConfigure,
  gz_rfid_system::RfidReader::ISystemPostUpdate,
  gz_rfid_system::RfidReader::ISystemReset)

GZ_ADD_PLUGIN_ALIAS(gz_rfid_system::RfidReader, "gz_rfid_system::RfidReader")