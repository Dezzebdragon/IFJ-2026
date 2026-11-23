import ifj26.*

@main def main(): Unit =
  val s = "b"
  val r = s match
    case "a" => 1
    case "b" => 2
    case _ => 0
  print(r)
  print("\n")
