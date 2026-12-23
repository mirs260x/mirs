#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/decorator_node.h"
#include "geometry_msgs/msg/polygon_stamped.hpp"
#include "opennav_coverage_msgs/msg/path_components.hpp"
#include "rclcpp/rclcpp.hpp"

/**
 * @brief 作業経路追従中だけ、刈取り列・折り返しと作業範囲を草刈り制御ノードへ送る。
 *
 * 作業範囲は経路と同じ座標系の単一ポリゴン [m] を受け付ける。
 * 子ノードの終了・中断時は空の経路を送る。経路配信が途絶えた場合は受信側で停止する。
 */
class CoverageWorkPhase : public BT::DecoratorNode
{
public:
  /**
   * @brief Nav2 の behavior tree に作業区間の配信ノードを生成する。
   * @param name ツリー内のノード名。
   * @param config Nav2 の blackboard と入出力ポートの設定。
   */
  CoverageWorkPhase(const std::string & name, const BT::NodeConfig & config)
  : BT::DecoratorNode(name, config),
    node_(config.blackboard->get<rclcpp::Node::SharedPtr>("node")),
    path_pub_(node_->create_publisher<PathComponents>("/coverage/mower_path", 1)),
    boundary_pub_(node_->create_publisher<PolygonStamped>("/coverage/mower_boundary", 1))
  {}

  /**
   * @brief 経路内訳、ポリゴン列、ポリゴンの座標系を入力として宣言する。
   * @return behavior tree の入力ポート一覧。
   */
  static BT::PortsList providedPorts()
  {
    return {
      BT::InputPort<PathComponents>("coverage_path"),
      BT::InputPort<std::vector<geometry_msgs::msg::Polygon>>("polygons"),
      BT::InputPort<std::string>("frame_id")
    };
  }

  /** @brief 作業区間の配信を終了し、子ノードの追従を中断する。 */
  void halt() override
  {
    stopPublishing();
    boundary_.clear();
    frame_.clear();
    BT::DecoratorNode::halt();
  }

private:
  using PathComponents = opennav_coverage_msgs::msg::PathComponents;
  using PolygonStamped = geometry_msgs::msg::PolygonStamped;

  BT::NodeStatus tick() override
  {
    setStatus(BT::NodeStatus::RUNNING);
    const auto status = child_node_->executeTick();
    if (status != BT::NodeStatus::RUNNING) {
      stopPublishing();
      boundary_.clear();
      frame_.clear();
      resetChild();
      return status;
    }

    const auto now = std::chrono::steady_clock::now();
    if (publishing_ && now - last_publish_ < std::chrono::milliseconds(100)) {
      return status;
    }

    auto path = getInput<PathComponents>("coverage_path");
    const auto polygons = getInput<std::vector<geometry_msgs::msg::Polygon>>("polygons");
    const auto frame = getInput<std::string>("frame_id");
    if (!path || !polygons || !frame || frame.value().empty() ||
      polygons.value().size() != 1 || frame.value() != path.value().header.frame_id)
    {
      stopPublishing();
      return status;
    }

    // 追従中に新しいゴールへ切り替わった場合は、計画済み経路に新しい範囲を組み合わせない。
    if (frame_.empty()) {
      frame_ = frame.value();
      boundary_ = polygons.value().front().points;
    }
    if (frame_ != frame.value() || boundary_ != polygons.value().front().points) {
      stopPublishing();
      return status;
    }

    // 同じ時刻印で経路と範囲を対応付け、別のゴールのデータが混ざるのを防ぐ。
    path.value().header.stamp = node_->now();
    PolygonStamped boundary;
    boundary.header = path.value().header;
    boundary.polygon.points = boundary_;
    boundary_pub_->publish(boundary);
    path_pub_->publish(path.value());
    last_publish_ = now;
    publishing_ = true;
    return status;
  }

  void stopPublishing()
  {
    if (publishing_) {
      path_pub_->publish(PathComponents{});
      publishing_ = false;
    }
  }

  rclcpp::Node::SharedPtr node_;
  rclcpp::Publisher<PathComponents>::SharedPtr path_pub_;
  rclcpp::Publisher<PolygonStamped>::SharedPtr boundary_pub_;
  std::chrono::steady_clock::time_point last_publish_;
  bool publishing_{false};
  std::string frame_;
  std::vector<geometry_msgs::msg::Point32> boundary_;
};

BT_REGISTER_NODES(factory)
{
  factory.registerNodeType<CoverageWorkPhase>("CoverageWorkPhase");
}
