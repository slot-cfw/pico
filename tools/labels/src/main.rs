use std::path::Path;
use std::process::ExitCode;
use std::time::Duration;

use labels::FetchError;

const ART_SERVER: &str = "https://art.slot-cfw.fyi/";
const DOWNLOAD_LIMIT: u64 = 32 * 1024 * 1024;

fn main() -> ExitCode {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let args: Vec<&str> = args.iter().map(String::as_str).collect();
    let result = match args[..] {
        ["card", root] => card(Path::new(root), false),
        ["card", root, "--all"] => card(Path::new(root), true),
        ["assets", dir] => labels::write_assets(Path::new(dir)).map(|()| true),
        ["menu", dir] => labels::write_menu(Path::new(dir)).map(|()| true),
        _ => {
            eprintln!("usage: labels card CARD [--all]\n       labels assets FOLDER\n       labels menu FOLDER");
            return ExitCode::from(2);
        }
    };
    match result {
        Ok(true) => ExitCode::SUCCESS,
        Ok(false) => ExitCode::FAILURE,
        Err(error) => {
            eprintln!("labels: {error}");
            ExitCode::FAILURE
        }
    }
}

fn card(root: &Path, all: bool) -> Result<bool, std::io::Error> {
    if !root.join("Games").is_dir() {
        return Err(std::io::Error::other(format!(
            "{} has no Games folder",
            root.display()
        )));
    }
    let agent: ureq::Agent = ureq::Agent::config_builder()
        .timeout_global(Some(Duration::from_secs(30)))
        .build()
        .into();
    let summary = labels::convert(root, all, Some(&|path| fetch(&agent, path)))?;
    println!(
        "{} carts written, {} already current, {} boxes and logos fetched",
        summary.written, summary.current, summary.art
    );
    if summary.offline {
        println!("some box art could not be downloaded; run this again when online");
    }
    for path in &summary.failed {
        println!("could not write {}", path.display());
    }
    Ok(summary.failed.is_empty())
}

fn fetch(agent: &ureq::Agent, path: &str) -> Result<Vec<u8>, FetchError> {
    let url = format!("{ART_SERVER}{path}");
    let mut response = agent.get(&url).call().map_err(|e| match e {
        ureq::Error::StatusCode(404) => FetchError::Missing,
        _ => FetchError::Offline,
    })?;
    response
        .body_mut()
        .with_config()
        .limit(DOWNLOAD_LIMIT)
        .read_to_vec()
        .map_err(|_| FetchError::Offline)
}
