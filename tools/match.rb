#!/usr/bin/env ruby
# frozen_string_literal: true

# Plays a match between two UCI engines and reports the difference in strength.
#
# Every opening in openings.txt is played twice, once with each color. Exits with 1 if an engine
# makes an illegal move, crashes, stops responding or loses on time.

require 'optparse'
require 'timeout'

class EngineError < StandardError; end

# A UCI engine running as a subprocess
class Engine
  STARTUP_SECONDS = 20

  attr_reader :name, :slowest_ms

  def initialize(name, command, options)
    @name = name
    @slowest_ms = 0
    @io = IO.popen(command, 'r+')
    begin
      send_line('uci')
      wait_for('uciok', STARTUP_SECONDS)
      options.each { |option, value| send_line("setoption name #{option} value #{value}") }
    rescue EngineError
      kill # The caller does not get the engine, so cannot end it
      raise
    end
  end

  def new_game
    send_line('ucinewgame')
    send_line('isready')
    wait_for('readyok', STARTUP_SECONDS)
  end

  # Returns the move and how many milliseconds it took
  def move(moves, go, limit_seconds)
    send_line(moves.empty? ? 'position startpos' : "position startpos moves #{moves.join(' ')}")
    start = now_ms
    send_line(go)
    reply = wait_for('bestmove', limit_seconds)
    elapsed = now_ms - start
    @slowest_ms = [@slowest_ms, elapsed].max
    move = reply.split[1]
    raise EngineError, "#{name} sent bestmove without a move" if move.nil?

    [move, elapsed]
  end

  def quit
    send_line('quit')
    status = wait_for_exit(STARTUP_SECONDS)
    raise EngineError, "#{name} did not exit after quit" if status.nil?
    raise EngineError, "#{name} exited with #{status.exitstatus}" unless status.success?
  end

  # Ends the process if it is still running
  def kill
    return if @io.closed?

    begin
      Process.kill(:KILL, @io.pid)
    rescue Errno::ESRCH
      # It has already exited
    end
    @io.close
  end

  private

  # Returns the exit status, or nil if the process was still running after `seconds`
  def wait_for_exit(seconds)
    deadline = now_ms + seconds * 1000
    while now_ms < deadline
      _, status = Process.wait2(@io.pid, Process::WNOHANG)
      if status
        @io.close
        return status
      end
      sleep 0.01
    end
    kill
    nil
  end

  def now_ms
    Process.clock_gettime(Process::CLOCK_MONOTONIC, :float_millisecond)
  end

  def send_line(line)
    @io.puts(line)
    @io.flush
  rescue SystemCallError, IOError
    raise EngineError, "#{name} crashed"
  end

  def wait_for(prefix, seconds)
    Timeout.timeout(seconds) do
      while (line = @io.gets)
        return line if line.start_with?(prefix)
      end
    end
    raise EngineError, "#{name} crashed"
  rescue Timeout::Error
    raise EngineError, "#{name} did not respond with #{prefix} within #{seconds} s"
  end
end

# Knows the rules, so that the engines do not have to be trusted
class Referee
  def initialize(command)
    @io = IO.popen([command], 'r+')
  end

  def judge(moves)
    @io.puts(moves.join(' '))
    @io.flush
    @io.gets.to_s.chomp
  end

  def close
    @io.close
  end
end

# Plays one game, and returns the result from white's side (1, 0.5 or 0), the reason and the moves
def play_game(white, black, referee, opening, config)
  moves = opening.dup
  clocks = { white => config[:base_ms], black => config[:base_ms] }
  [white, black].each(&:new_game)

  loop do
    status, detail = referee.judge(moves).split(' ', 2)
    case status
    when 'ongoing' then nil
    when '1-0' then return [1.0, detail, moves]
    when '0-1' then return [0.0, detail, moves]
    when '1/2-1/2' then return [0.5, detail, moves]
    when 'illegal'
      raise EngineError, "#{(moves.length.odd? ? white : black).name} played #{detail}, " \
                         "which is illegal, after #{moves[0..-2].join(' ')}"
    else raise 'The referee crashed'
    end

    mover = detail == 'white' ? white : black
    if config[:nodes]
      go = "go nodes #{config[:nodes]}"
      limit = 60
    else
      go = "go wtime #{clocks[white].floor} btime #{clocks[black].floor} " \
           "winc #{config[:increment_ms]} binc #{config[:increment_ms]}"
      limit = clocks[mover] / 1000 + 10
    end

    move, elapsed = mover.move(moves, go, limit)
    unless config[:nodes]
      clocks[mover] -= elapsed
      if clocks[mover] < -config[:margin_ms]
        raise EngineError, "#{mover.name} lost on time by #{-clocks[mover].round} ms, " \
                           "after #{moves.join(' ')}"
      end
      clocks[mover] = [clocks[mover], 0].max + config[:increment_ms]
    end
    moves << move
  end
end

def elo(score)
  score = [[score, 0.001].max, 0.999].min
  -400 * Math.log10(1 / score - 1)
end

# The difference in Elo and the 95% confidence interval around it, from the results per game
def describe(results)
  count = results.length
  mean = results.sum / count
  variance = results.sum { |result| (result - mean)**2 } / count
  if variance.zero?
    return format('%+d Elo (95%%: unknown, as every game had the same result)', elo(mean))
  end

  margin = 1.96 * Math.sqrt(variance / count)
  format('%+d Elo (95%%: %+d to %+d)', elo(mean), elo(mean - margin), elo(mean + margin))
end

config = { games: 80, base_ms: 5000, increment_ms: 50, margin_ms: 50, concurrency: 1,
           options: [{}, {}] }
parser = OptionParser.new do |opts|
  opts.banner = 'usage: match.rb --referee PATH [options] ENGINE1 [ENGINE2]'
  opts.on('--referee PATH', 'The referee executable from the build') { |v| config[:referee] = v }
  opts.on('--games N', Integer, 'Default: 80') { |v| config[:games] = v }
  opts.on('--time BASE+INC', 'In seconds. Default: 5+0.05') do |v|
    base, increment = v.split('+').map(&:to_f)
    config[:base_ms] = (base * 1000).round
    config[:increment_ms] = ((increment || 0) * 1000).round
  end
  opts.on('--nodes N', Integer, 'Nodes per move, instead of a clock') { |v| config[:nodes] = v }
  opts.on('--margin MS', Integer, 'Allowed overtime. Default: 50') { |v| config[:margin_ms] = v }
  opts.on('--concurrency N', Integer, 'Games at a time') { |v| config[:concurrency] = v }
  opts.on('--verbose', 'Print the moves of each game') { config[:verbose] = true }
  [1, 2].each do |n|
    opts.on("--option#{n} NAME=VALUE", "Set a UCI option of engine #{n}. Repeatable") do |v|
      name, value = v.split('=', 2)
      config[:options][n - 1][name] = value
    end
  end
end
parser.parse!
abort(parser.help) if config[:referee].nil? || ARGV.empty? || ARGV.length > 2

commands = [ARGV[0], ARGV[1] || ARGV[0]]
openings = File.readlines(File.join(__dir__, 'openings.txt')).map(&:split)
queue = Queue.new
config[:games].times { |i| queue << i }
results = [] # From engine 1's side
lock = Mutex.new
failure = nil

threads = Array.new(config[:concurrency]) do
  Thread.new do
    referee = Referee.new(config[:referee])
    engines = []
    2.times { |i| engines << Engine.new("engine #{i + 1}", [commands[i]], config[:options][i]) }
    until failure
      game = begin
        queue.pop(true)
      rescue ThreadError
        break
      end
      pair = game.even? ? engines : engines.reverse
      score, reason, moves = play_game(*pair, referee, openings[game / 2 % openings.length], config)
      lock.synchronize do
        results << (game.even? ? score : 1 - score)
        puts "Game #{game + 1}: engine 1 scored #{results.last} in #{moves.length} plies, #{reason}"
        puts moves.join(' ') if config[:verbose]
        $stdout.flush
      end
    end
    engines.each(&:quit)
    referee.close
  rescue EngineError => e
    failure = e.message
  ensure
    engines&.each(&:kill)
  end
end
threads.each(&:join)

unless results.empty?
  wins, draws, losses = [1.0, 0.5, 0.0].map { |score| results.count(score) }
  puts "Engine 1 won #{wins}, drew #{draws} and lost #{losses}: #{describe(results)}"
end
abort("Failed: #{failure}") if failure
