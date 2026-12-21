const fs = require('fs');

const VERSIONS = [
  ['GQNE5D', 'GameCube'],
  ['SLUS_208.81', 'PS2'],
  ['4D570019', 'Xbox'],
];
const MARKER = '<!-- objdiff-function-report';
const COMMENT_LIMIT = 64000;
const BLOCK_START_SIZE = 1000;

function combine(dir, runUrl) {
  return VERSIONS.map(([version, platform]) => {
    const file = `${dir}/${version}.md`;
    return fs.existsSync(file)
      ? fs.readFileSync(file, 'utf8')
      : `## ${platform} ${version}\n\n❌ The build or report failed; see the [build log](${runUrl}).\n`;
  }).filter(section => section.trim()).join('\n');
}

function pack(text, limit) {
  const parts = [];
  let part = [];
  let size = 0;
  let block = null;
  const add = line => {
    part.push(line);
    size += line.length + 1;
  };
  for (const line of text.split('\n')) {
    const needed = line.startsWith('<details') ? BLOCK_START_SIZE : line.length + 1;
    const splittable = line && (!block || (block.inRows && line !== block.close.at(-1)));
    if (splittable && size + needed > limit) {
      parts.push([...part, ...(block?.close ?? [])].join('\n'));
      part = [];
      size = 0;
      block?.open.forEach(add);
    }
    add(line);
    if (block && line === block.close.at(-1)) {
      block = null;
    } else if (block && !block.inRows) {
      block.open.push(line);
      block.inRows = line.startsWith('| --- ');
    } else if (line.startsWith('<details')) {
      block = { open: [line], close: ['', '</details>'], inRows: false };
    } else if (line === '```') {
      block = { open: [line], close: [line], inRows: true };
    }
  }
  return [...parts, part.join('\n')];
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
  const text = combine(dir, `${context.serverUrl}/${owner}/${repo}/actions/runs/${runId}`);
  const parts = pack(text, limit);
  const bodies = parts.map((part, index) => {
    const footer = parts.length > 1 ? `\n<sub>Part ${index + 1} of ${parts.length}.</sub>\n` : '';
    return `${MARKER} -->\n${part}${footer}`;
  });

  const comments = await github.paginate(github.rest.issues.listComments, { owner, repo, issue_number, per_page: 100 });
  const previous = comments.filter(comment => comment.user?.type === 'Bot' && comment.body?.startsWith(MARKER));
  for (const [index, body] of bodies.entries()) {
    const comment = previous[index];
    if (!comment) {
      await github.rest.issues.createComment({ owner, repo, issue_number, body });
    } else if (comment.body !== body) {
      await github.rest.issues.updateComment({ owner, repo, comment_id: comment.id, body });
    }
  }
  for (const comment of previous.slice(bodies.length)) {
    await github.rest.issues.deleteComment({ owner, repo, comment_id: comment.id });
  }
};
