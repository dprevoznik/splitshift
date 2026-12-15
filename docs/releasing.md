# Release Splitshift

Publish the existing `cartridge/splitshift.gbc` from a specific commit. The release tag should point to that commit, and the release should include the ROM as a standalone download.

## Publish on GitHub

1. Open [New release](https://github.com/dprevoznik/splitshift/releases/new).
2. Choose a new tag, such as `v1`, and target the commit that contains the verified ROM. If you select `main`, check its current commit first.
3. Enter a title such as **Splitshift v1** and a short note about what changed. Tell players that `splitshift.gbc` runs on a ModRetro Chromatic or a Game Boy Color emulator.
4. Attach `cartridge/splitshift.gbc`, then save a draft. Check the tag, target, and attached file before publishing.
5. After publishing, download `splitshift.gbc` from the release and compare it byte for byte with the ROM in the tagged commit.

See [GitHub’s release instructions](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository).

## Publish with GitHub CLI

Run this from the Splitshift checkout using an existing GitHub CLI session with write access to this repo. Change the tag and notes for the release.

```sh
set -eu
repo=dprevoznik/splitshift
tag=v1
git fetch origin main
commit=$(git rev-parse origin/main)
release_dir=$(mktemp -d)
git show "$commit:cartridge/splitshift.gbc" > "$release_dir/splitshift.gbc"

gh release create "$tag" "$release_dir/splitshift.gbc" \
  --repo "$repo" --target "$commit" --draft \
  --title "Splitshift $tag" \
  --notes 'Download splitshift.gbc to play on a ModRetro Chromatic or Game Boy Color emulator.'

gh release download "$tag" --repo "$repo" \
  --pattern splitshift.gbc --dir "$release_dir/download"
cmp "$release_dir/splitshift.gbc" "$release_dir/download/splitshift.gbc"
gh release edit "$tag" --repo "$repo" --draft=false
curl --fail --location --output "$release_dir/published.gbc" \
  "https://github.com/$repo/releases/download/$tag/splitshift.gbc"
cmp "$release_dir/splitshift.gbc" "$release_dir/published.gbc"
```

## Repository-scoped automation

The `v0` release used a one-time GitHub Actions workflow on a temporary branch. The workflow used the built-in `GITHUB_TOKEN` with `contents: write` for Splitshift, verified the ROM from the target commit, uploaded it to a draft, compared the downloaded asset, and published the draft. The workflow then removed its temporary branch. GitHub automatically supplies the token at runtime, so this method requires no stored personal credential. [GitHub Actions token documentation](https://docs.github.com/en/actions/concepts/security/github_token)
