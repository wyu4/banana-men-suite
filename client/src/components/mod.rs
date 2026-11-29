mod board_panel;
mod camera_panel;
mod console_panel;
mod control_panel;
mod network_manager;
mod recording_panel;
mod restart_panel;
mod sensor_graph;
mod settings_panel;

pub use board_panel::BoardPanel;
pub use camera_panel::CameraPanel;
pub use console_panel::ConsolePanel;
pub use control_panel::ControlPanel;
pub use network_manager::use_board_websocket;
pub use network_manager::SocketAction;
pub use recording_panel::RecordingPanel;
pub use restart_panel::RestartPanel;
pub use settings_panel::SettingsPanel;
