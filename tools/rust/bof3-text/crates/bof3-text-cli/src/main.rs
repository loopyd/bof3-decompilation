mod cli;
mod corpus;
mod inputs;
mod logging;
#[path = "../../../../media_package.rs"]
mod media_package;
mod publication;
mod source_package;
mod storage;
#[path = "../../../../bof3-textures/crates/bof3-textures-cli/src/source_package.rs"]
mod texture_package;

fn main() {
    std::process::exit(cli::main(std::env::args_os().collect()));
}
