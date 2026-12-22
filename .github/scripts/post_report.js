const fs = require('fs');

const VERSIONS = [
  ['GQNE5D', 'GameCube'],
  ['SLUS_208.81', 'PS2'],
  ['4D570019', 'Xbox'],
];
const MARKER = '<!-- objdiff-function-report';
const COMMENT_LIMIT = 64000;
const NOTE_RESERVE = 250;

const markerOf = version => `${MARKER}:${version} -->`;

function readSection(dir, version, platform, runUrl) {
  const file = `${dir}/${version}.md`;
  return fs.existsSync(file)
    ? fs.readFileSync(file, 'utf8')
    : `## ${platform} ${version}\n\n❌ The build or report failed; see the [build log](${runUrl}).\n`;
}

function findLists(lines) {
  const lists = [];
  let summary = '';
  let list = null;
  let fenced = false;
  lines.forEach((line, index) => {
    if (line.startsWith('<summary>')) summary = line;
    if (line === '```') {
      fenced = !fenced;
      list = fenced ? { start: index + 1, rows: 0, fenced, first: true } : null;
      if (list) lists.push(list);
    } else if (fenced) {
      list.rows += 1;
    } else if (line.startsWith('| --- ')) {
      list = summary ? { start: index + 1, rows: 0, fenced, first: summary.includes('Regressions') } : null;
      if (list) lists.push(list);
      summary = '';
    } else if (list && line.startsWith('| ')) {
      list.rows += 1;
    } else {
      list = null;
    }
  });
  return lists;
}

function fit(text, limit, runUrl) {
  if (text.length <= limit) return text;
  const lines = text.split('\n');
  const lists = findLists(lines);
  const listed = new Set();
  for (const list of lists) {
    list.kept = 0;
    for (let offset = 0; offset < list.rows; offset += 1) listed.add(list.start + offset);
  }
  let room = limit - lists.length * NOTE_RESERVE
    - lines.reduce((size, line, index) => size + (listed.has(index) ? 0 : line.length + 1), 0);

  for (const first of [true, false]) {
    let open = lists.filter(list => list.first === first);
    while (open.length) {
      open = open.filter(list => {
        if (list.kept === list.rows) return false;
        const size = lines[list.start + list.kept].length + 1;
        if (size > room) return false;
        room -= size;
        list.kept += 1;
        return true;
      });
    }
  }

  for (const list of [...lists].reverse()) {
    if (list.kept === list.rows) continue;
    let omitted = list.rows - list.kept;
    const counted = list.fenced && /^\.\.\. and (\d+) more$/.exec(lines[list.start + list.rows - 1]);
    if (counted) omitted += Number(counted[1]) - 1;
    const note = list.fenced
      ? [`... and ${omitted} more (full report in the job summary of the build run)`]
      : ['', `_${omitted} more. Full report in the [job summary](${runUrl})._`];
    lines.splice(list.start + list.kept, list.rows - list.kept, ...note);
  }

  const result = lines.join('\n');
  if (result.length <= limit) return result;
  const cut = `\n\n_Report cut off. Full report in the [job summary](${runUrl})._\n`;
  return result.slice(0, limit - cut.length) + cut;
}

function versionOf(body) {
  const marked = /^<!-- objdiff-function-report:([^\s:]+)/.exec(body);
  if (marked) return marked[1];
  const heading = body.split('\n')[1] ?? '';
  return VERSIONS.map(([version]) => version).find(version => heading.startsWith('## ') && heading.includes(version));
}

async function findPullRequest({ github, context }) {
  if (context.payload.pull_request) return context.payload.pull_request.number;
  const run = context.payload.workflow_run;
  const pulls = await github.paginate(github.rest.pulls.list, {
    ...context.repo,
    state: 'open',
    head: `${run.head_repository.owner.login}:${run.head_branch}`,
    per_page: 100,
  });
  return pulls.find(pull => pull.head.sha === run.head_sha)?.number;
}

module.exports = async ({ github, context, core, dir = 'sections', limit = COMMENT_LIMIT }) => {
  const issue_number = await findPullRequest({ github, context });
  if (!issue_number) {
    core.notice('No open pull request has this commit as its head; nothing to comment on.');
    return;
  }

  const runId = context.payload.workflow_run?.id ?? context.runId;
  const { owner, repo } = context.repo;
  const runUrl = `${context.serverUrl}/${owner}/${repo}/actions/runs/${runId}`;
  const comments = await github.paginate(github.rest.issues.listComments, { owner, repo, issue_number, per_page: 100 });
  const previous = comments.filter(comment => comment.user?.type === 'Bot' && comment.body?.startsWith(MARKER));
  const reused = new Set();

  for (const [version, platform] of VERSIONS) {
    const section = readSection(dir, version, platform, runUrl);
    if (!section.trim()) continue;
    const marker = markerOf(version);
    const body = `${marker}\n${fit(section, limit - marker.length - 1, runUrl)}`;
    const comment = previous.find(item => item.body.startsWith(marker))
      ?? previous.find(item => versionOf(item.body) === version);
    if (!comment) {
      await github.rest.issues.createComment({ owner, repo, issue_number, body });
      continue;
    }
    reused.add(comment.id);
    if (comment.body !== body) {
      await github.rest.issues.updateComment({ owner, repo, comment_id: comment.id, body });
    }
  }
  for (const comment of previous.filter(item => !reused.has(item.id))) {
    await github.rest.issues.deleteComment({ owner, repo, comment_id: comment.id });
  }
};
