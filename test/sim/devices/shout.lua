-- A UART device that answers each line in capitals.
return {
  new = function(config)
    local d = { line = "" }
    function d:uart_tx(b)
      d.line = d.line .. string.char(b)
      if b == 10 then
        uart_send(string.upper(d.line))
        d.line = ""
      end
    end
    return d
  end,
}
