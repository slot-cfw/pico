use std::path::Path;
use std::process::ExitCode;

fn main() -> ExitCode {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let args: Vec<&str> = args.iter().map(String::as_str).collect();
    let result = match args[..] {
        ["card", root] => card(Path::new(root), false),
        ["card", root, "--all"] => card(Path::new(root), true),
        ["assets", dir] => labels::write_assets(Path::new(dir)).map(|()| true),
        _ => {
            eprintln!("usage: labels card CARD [--all]\n       labels assets FOLDER");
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
    let summary = labels::convert(root, all)?;
    println!(
        "{} written, {} already current",
        summary.written, summary.current
    );
    for path in &summary.failed {
        println!("could not write {}", path.display());
    }
    Ok(summary.failed.is_empty())
}
