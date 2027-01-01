"""Archipelago client: links the multiworld server to the mod inside Quantum Conundrum."""
import asyncio
from collections.abc import Sequence

from CommonClient import ClientCommandProcessor, CommonContext, get_base_parser, gui_enabled, handle_url_arg, logger, server_loop
from NetUtils import ClientStatus, SlotType
from Utils import async_start

from .checks import JUICE, check_letters, count_deaths, find_checks, levels_with_checks, ready_levels, wanted_state
from .items import GAME
from .names import name_for_game
from .locations import location_name_to_id

MOD_PORT = 38200


class QCCommandProcessor(ClientCommandProcessor):
    def _cmd_game(self):
        """Shows whether the game is connected."""
        self.output("Quantum Conundrum is connected." if self.ctx.game_ready else
                    "Quantum Conundrum is not connected. Start the game with the mod, then wait a few seconds.")

    def _cmd_levels(self):
        """Lists the levels you can play now, and what the final level needs."""
        self.output("\n".join(self.ctx.open_titles()) or "No levels yet.")
        if "science_juice_required" in self.ctx.slot_data:
            final, have, need = self.ctx.goal()
            self.output(f"The final level is {final.title}. You have {have} {JUICE}, and need {need} of the {self.ctx.slot_data['science_juice_total']}.")

    def _cmd_deathlink(self):
        """Turns DeathLink on or off, until you close the client."""
        self.ctx.death_link = not self.ctx.death_link
        async_start(self.ctx.update_death_link(self.ctx.death_link), name="Update DeathLink")
        self.output(f"DeathLink is {'on' if self.ctx.death_link else 'off'}.")


class QCContext(CommonContext):
    command_processor = QCCommandProcessor
    game = GAME
    items_handling = 0b111

    def __init__(self, server_address, password, mod_port=MOD_PORT):
        super().__init__(server_address, password)
        self.mod_port = mod_port
        self.slot_data: dict = {}
        self.seed = ""
        self.game_ready = False
        self.announced = 0  # items already shown in the game
        self.messages: list[str] = []
        self.death_link: bool | None = None  # None until the YAML option is known; /deathlink changes it
        self.deaths: int | None = None  # deaths the game had counted when we last looked
        self.killed_by = ""  # a death from someone else that the game still has to get

    async def server_auth(self, password_requested: bool = False):
        if password_requested and not self.password:
            await super().server_auth(password_requested)
        await self.get_username()
        await self.send_connect()

    def on_package(self, cmd: str, args: dict):
        if cmd == "RoomInfo":
            self.seed = args["seed_name"]
        elif cmd == "Connected":
            self.slot_data = args["slot_data"]
            self.announced = -1
        elif cmd == "ReceivedItems":
            if self.announced < 0:  # items from earlier sessions are not news
                self.announced = len(self.items_received)
        elif cmd == "PrintJSON" and args.get("type") == "ItemSend":
            item = args["item"]
            if item.player == self.slot and args["receiving"] != self.slot:
                self.messages.append(f"Sent {self.item_names.lookup_in_slot(item.item, args['receiving'])} to "
                                     f"{self.player_names[args['receiving']]}")

    def on_deathlink(self, data: dict) -> None:
        super().on_deathlink(data)
        if self.death_link:
            self.killed_by = data.get("cause") or f"{data['source']} died"

    async def share_deaths(self, answer: str, ask) -> None:
        """Sends a death of the player to the others, and a death of the others to the game. The game doesn't count the deaths we cause."""
        from .data import LEVELS
        deaths, map_name = count_deaths(answer)
        if deaths is None:
            return
        if self.deaths is not None and deaths > self.deaths and self.death_link:
            title = next((level.title for level in LEVELS if level.map == map_name), "")
            await self.send_death(f"{self.player_names[self.slot]} died{' in ' + title if title else ''}")
        self.deaths = deaths
        if self.killed_by:
            text, self.killed_by = self.game_text(self.killed_by), ""
            await ask(f'ap kill "{text}"')

    @staticmethod
    def game_text(text: str) -> str:
        return " ".join(text.replace('"', "'").split()).encode("ascii", "replace").decode()[:110]

    def other_players(self) -> list[str]:
        """The names of the other real players, for the {player} in the lines on the death screen."""
        names = []
        for slot, info in self.slot_info.items():
            if slot not in (0, self.slot) and info.type == SlotType.player:  # 0 is the server
                # with an alias, the server makes it "alias (name)"
                alias = self.player_names.get(slot, info.name).removesuffix(f" ({info.name})")
                name = name_for_game(alias) or name_for_game(info.name)
                if name:
                    names.append(name)
        return sorted(set(names))

    def item_list(self) -> list[str]:
        return [self.item_names.lookup_in_game(item.item) for item in self.items_received]

    def open_titles(self) -> list[str]:
        from .data import LEVELS
        maps = wanted_state(self.item_list(), self.slot_data, self.finished_count())[2] if self.slot_data else []
        return [level.title for level in LEVELS if level.map in maps]

    def goal(self) -> tuple:
        """The final level, and how much Science Juice there is and must be."""
        from .data import LEVELS
        return (next(level for level in LEVELS if level.map == self.slot_data["final_level"]), self.item_list().count(JUICE),
                self.slot_data["science_juice_required"])

    def finished_count(self) -> int:
        from .data import LEVELS
        from .locations import location_name
        return sum(location_name_to_id[location_name(level, "finish")] in self.checked_locations for level in LEVELS)

    def make_gui(self):
        ui = super().make_gui()
        ui.base_title = "Archipelago Quantum Conundrum Client"
        return ui

    async def play(self, ask) -> None:
        """One connection to the mod. ask() sends a command and returns its answer."""
        started = ""
        shown_state = shown_goal = shown_players = None
        self.deaths, self.killed_by = None, ""
        while not self.exit_event.is_set():
            if self.server and self.slot and self.slot_data:
                key = f"{self.seed}_{self.slot}"
                if started != key:
                    answer = await ask(f"ap start {key}")
                    if answer not in ("new", "same"):  # no player yet, the game is still starting
                        await asyncio.sleep(1)
                        continue
                    started, shown_state, shown_goal, shown_players = key, None, None, None
                    self.game_ready = True
                    if self.death_link is None:
                        self.death_link = bool(self.slot_data.get("death_link"))
                        await self.update_death_link(self.death_link)
                    logger.info("Quantum Conundrum connected. Pick a level with Level Select in the game's menu.")
                    self.messages.append("Connected to Archipelago")
                dims, locked, maps = wanted_state(self.item_list(), self.slot_data, self.finished_count())
                todo = levels_with_checks(maps, set(self.missing_locations), self.slot_data, self.finished_game)
                state = f"ap state {','.join(dims) or '-'} {','.join(locked) or '-'} {','.join(maps) or '-'} " \
                        f"{','.join(todo) or '-'} {','.join(ready_levels(todo, dims, locked, set(self.missing_locations), self.slot_data)) or '-'} " \
                        f"{','.join(check_letters(self.server_locations, set(self.missing_locations), self.slot_data, self.finished_game)) or '-'}"
                if state != shown_state and await ask(state) == "ok":
                    shown_state = state
                if "science_juice_required" in self.slot_data:
                    final, have, need = self.goal()
                    goal = f"ap goal {final.map} {have} {need} {self.slot_data['science_juice_total']}"
                    if goal != shown_goal and await ask(goal):
                        shown_goal = goal
                players = self.other_players()
                if players != shown_players and await ask(" ".join(["ap players"] + [f'"{name}"' for name in players])) == "ok":
                    shown_players = players
                if self.announced >= 0:
                    juice = self.item_list()[:self.announced].count(JUICE)
                    for item in self.items_received[self.announced:]:
                        sender = "" if item.player == self.slot else f" from {self.player_names[item.player]}"
                        name = self.item_names.lookup_in_game(item.item)
                        self.messages.append(f"Got {name}{sender}")
                        if name == JUICE and "science_juice_required" in self.slot_data:
                            juice += 1
                            final, _, need = self.goal()
                            if juice <= need:
                                self.messages[-1] += f" ({juice} of {need})"
                            if juice == need:
                                self.messages.append(f"The final level is open: {final.title}!")
                    self.announced = len(self.items_received)
                while self.messages:
                    await ask(f'ap say "{self.game_text(self.messages.pop(0))}"')
                answer = await ask("ap poll")
                await self.report(answer)
                await self.share_deaths(answer, ask)
            await asyncio.sleep(0.5)

    async def report(self, answer: str) -> None:
        checks, won = find_checks(answer, self.slot_data)
        new = checks & set(self.missing_locations) - self.locations_checked
        if new:
            self.locations_checked |= new
            await self.send_msgs([{"cmd": "LocationChecks", "locations": sorted(new)}])
        if won and not self.finished_game:
            self.finished_game = True
            await self.send_msgs([{"cmd": "StatusUpdate", "status": ClientStatus.CLIENT_GOAL}])
            self.messages.append("You finished your goal!")

    async def game_loop(self) -> None:
        while not self.exit_event.is_set():
            writer = None
            try:
                reader, writer = await asyncio.open_connection("127.0.0.1", self.mod_port)

                async def ask(line: str) -> str:
                    writer.write((line + "\n").encode("utf-8"))
                    await writer.drain()
                    lines = []
                    while True:
                        got = await asyncio.wait_for(reader.readline(), 30)
                        if not got:
                            raise ConnectionError("the game closed the connection")
                        text = got.decode("latin-1").rstrip("\n")
                        if text == ".":
                            return "\n".join(lines)
                        lines.append(text)
                await self.play(ask)
            except (OSError, asyncio.TimeoutError) as error:
                if self.game_ready:
                    logger.info(f"Lost the connection to Quantum Conundrum ({error or 'no answer'}). Waiting for it to come back.")
            except Exception as error:
                logger.exception(error)
            finally:
                self.game_ready = False
                if writer:
                    writer.close()
            await asyncio.sleep(2)


async def main(args) -> None:
    ctx = QCContext(args.connect, args.password, args.mod_port)
    ctx.auth = args.name
    ctx.server_task = asyncio.create_task(server_loop(ctx), name="server loop")
    if gui_enabled:
        ctx.run_gui()
    ctx.run_cli()
    game = asyncio.create_task(ctx.game_loop(), name="game loop")
    await ctx.exit_event.wait()
    game.cancel()
    await ctx.shutdown()


def launch(*args: Sequence[str]) -> None:
    parser = get_base_parser(description="Quantum Conundrum client")
    parser.add_argument("--name", default=None, help="Slot name to connect as.")
    parser.add_argument("--mod-port", type=int, default=MOD_PORT, help="Port the mod listens on.")
    parser.add_argument("url", nargs="?", help="Archipelago connection url")
    asyncio.run(main(handle_url_arg(parser.parse_args(args))))
