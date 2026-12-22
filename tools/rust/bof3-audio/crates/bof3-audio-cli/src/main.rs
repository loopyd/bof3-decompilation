mod cli;
mod inputs;
#[path = "../../../../media_package.rs"]
mod media_package;
mod player;
mod publication;
mod source_package;

type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;

fn main() -> std::process::ExitCode {
    match cli::run(std::env::args_os().skip(1)) {
        Ok(code) => std::process::ExitCode::from(code),
        Err(error) => {
            eprintln!("bof3-audio: {error}");
            std::process::ExitCode::from(2)
        }
    }
}
