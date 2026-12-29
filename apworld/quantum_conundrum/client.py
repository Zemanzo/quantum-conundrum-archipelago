"""Archipelago client: links the multiworld server to the mod inside Quantum Conundrum."""
import asyncio
from collections.abc import Sequence

from CommonClient import ClientCommandProcessor, CommonContext, get_base_parser, gui_enabled, handle_url_arg, logger, server_loop
from NetUtils import ClientStatus

from .checks import check_letters, find_checks, levels_with_checks, ready_levels, wanted_state
from .items import GAME
from .locations import location_name_to_id

MOD_PORT = 38200


class QCCommandProcessor(ClientCommandProcessor):
    def _cmd_game(self):
        """Shows whether the game is connected."""
        self.output("Quantum Conundrum is connected." if self.ctx.game_ready else
                    "Quantum Conundrum is not connected. Start the game with the mod, then wait a few seconds.")

    def _cmd_levels(self):
        """Lists the levels you can play now."""
        self.output("\n".join(self.ctx.open_titles()) or "No levels yet.")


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

    def item_list(self) -> list[str]:
        return [self.item_names.lookup_in_game(item.item) for item in self.items_received]

    def open_titles(self) -> list[str]:
        from .data import LEVELS
        maps = wanted_state(self.item_list(), self.slot_data, self.finished_count())[2] if self.slot_data else []
        return [level.title for level in LEVELS if level.map in maps]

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
        shown_state = None
        while not self.exit_event.is_set():
            if self.server and self.slot and self.slot_data:
                key = f"{self.seed}_{self.slot}"
                if started != key:
                    answer = await ask(f"ap start {key}")
                    if answer not in ("new", "same"):  # no player yet, the game is still starting
                        await asyncio.sleep(1)
                        continue
                    started, shown_state = key, None
                    self.game_ready = True
                    logger.info("Quantum Conundrum connected. Pick a level with Level Select in the game's menu.")
                    self.messages.append("Connected to Archipelago")
                dims, locked, maps = wanted_state(self.item_list(), self.slot_data, self.finished_count())
                todo = levels_with_checks(maps, set(self.missing_locations), self.slot_data, self.finished_game)
                state = f"ap state {','.join(dims) or '-'} {','.join(locked) or '-'} {','.join(maps) or '-'} " \
                        f"{','.join(todo) or '-'} {','.join(ready_levels(todo, dims, locked, set(self.missing_locations), self.slot_data)) or '-'} " \
                        f"{','.join(check_letters(self.server_locations, set(self.missing_locations), self.slot_data, self.finished_game)) or '-'}"
                if state != shown_state and await ask(state) == "ok":
                    shown_state = state
                if self.announced >= 0:
                    for item in self.items_received[self.announced:]:
                        sender = "" if item.player == self.slot else f" from {self.player_names[item.player]}"
                        self.messages.append(f"Got {self.item_names.lookup_in_game(item.item)}{sender}")
                    self.announced = len(self.items_received)
                while self.messages:
                    text = self.messages.pop(0).replace('"', "'").encode("ascii", "replace").decode()[:110]
                    await ask(f'ap say "{text}"')
                await self.report(await ask("ap poll"))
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
                    writer.write((line + "\n").encode("latin-1"))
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
