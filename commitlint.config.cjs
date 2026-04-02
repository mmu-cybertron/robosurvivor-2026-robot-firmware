module.exports = {
  extends: ['@commitlint/config-conventional'],
  rules: {
    'header-max-length': [2, 'always', 72],
    'body-max-line-length': [0],
    'type-enum': [
      2,
      'always',
      ['feat', 'fix', 'refactor', 'test', 'build', 'ci', 'docs', 'chore'],
    ],
    'scope-enum': [
      2,
      'always',
      ['app', 'platform', 'bsp', 'cubemx', 'generated', 'ci', 'docs', 'repo', 'deps', 'deps-dev'],
    ],
  },
};
