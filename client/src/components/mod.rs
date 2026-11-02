mod board_panel;
mod camera_panel;
mod control_panel;
mod network_manager;

pub use board_panel::BoardPanel;
pub use camera_panel::CameraPanel;
pub use control_panel::ControlPanel;
pub use network_manager::use_board_websocket;
pub use network_manager::SocketAction;
